#pragma once

#include <coroutine>
#include <optional>
#include <exception>

#include "task.h"
#include "async_thread_shared.h"
#include "thread_data.h"

using namespace std;

// Class is not thread-safe, use pinned_shared for multithreading

template <typename PinT>
struct Token {
    Token(PinT& taskt) {
        tdata->schedule(taskt.handle);
        taskt.detach();
    }
};

struct handoff {
    bool destroy_on_end;
    coroutine_handle<> continuation;
    handoff(bool destroy_on_end, coroutine_handle<> handle) noexcept: destroy_on_end(destroy_on_end), continuation(handle) { }

    bool await_ready() noexcept {
        return destroy_on_end;
    }

    coroutine_handle<> await_suspend(coroutine_handle<> handle) noexcept {
        if (continuation)
            return continuation;
        else
            return noop_coroutine();
    }

    void await_resume() noexcept { }
};

template <typename T>
struct promise_type;

template <typename T>
struct pinned : task {
    struct promise_type {
        coroutine_handle<> continuation;
        bool destroy_on_end = false;
        optional<T> return_obj;
        shared_ptr<atomic<int>> finish_counter;
        exception_ptr exception;
        template <typename U>
        void return_value(U&& returned) {
            return_obj.emplace(std::forward<U>(returned));
        }
        pinned<T> get_return_object() { return pinned<T>(*this); }
        suspend_always initial_suspend() noexcept { return {}; }
        handoff final_suspend() noexcept {
            if (finish_counter && --(*finish_counter))
                continuation = nullptr;
            return handoff(destroy_on_end, continuation);
        }
        void unhandled_exception() {
            exception = current_exception();
        }
    };

    pinned(promise_type& promise);

    pinned(pinned& other) = delete;
    pinned operator=(pinned& other) = delete;

    pinned(pinned&& other);

    pinned& operator=(pinned&& other);

    ~pinned();

    bool await_ready();

    coroutine_handle<> await_suspend(coroutine_handle<> current);

    T await_resume();

    bool initial_completion();

    /* We typically hand over control on co_await, but this is useful
     * when calling from root node, as we don't want coroutines in the runtime
     *
     * TODO: only for calling after initial suspend, will skip over any co_awaits
     */
    void resume() override;

    Token<pinned<T>> start();

    /*
     * Coroutine is either finished (and suspended) or it is not finished.
     * Either way, it is still observable. We delete if it is done, and
     * stop managing its lifetime if it is not, as well as tell it to clean itself
     * up.
     */
    void detach();

    void schedule_self(shared_ptr<atomic<int>> counter, shared_ptr<task> self, coroutine_handle<> resume);

    /**
     * Will execute on same thread as caller of this function
     * Do not use original object after calling this function, it is moved from. To call multiple downstream,
     * have a co_await AllOf() in the then function.
     * Investigate: if cpp language features (relocating prvalues P2785) can maintain correct lifetimes
     */
    pinned<void> then(function<void(T)> on_completion);

    using Handle = coroutine_handle<promise_type>;
    Handle handle;
};

// Can't specialize outside of a namespace scope, so we are not able to use a specialized promise type
// thus we specialize the whole task type
template <>
struct pinned<void> : task {
    struct promise_type {
        coroutine_handle<> continuation;
        bool destroy_on_end = false;
        shared_ptr<atomic<int>> finish_counter;
        exception_ptr exception;
        // No return object!
        void return_void() { }
        pinned<void> get_return_object() { return pinned<void>(*this); }
        suspend_always initial_suspend() noexcept { return {}; }
        handoff final_suspend() noexcept {
            if (finish_counter && --(*finish_counter))
                continuation = nullptr;
            return handoff(destroy_on_end, continuation);
        }
        void unhandled_exception() {
            exception = current_exception();
        }
    };

    pinned(promise_type& promise) {
        handle = Handle::from_promise(promise);
    }

    pinned(pinned& other) = delete;
    pinned operator=(pinned& other) = delete;

    pinned(pinned&& other) {
        handle = other.handle;
        other.handle = nullptr;
    }

    pinned& operator=(pinned&& other) {
        handle = other.handle;
        other.handle = nullptr;
        return *this;
    }

    ~pinned() {
        if (handle)
            handle.destroy();
    }

    bool await_ready() { return false; }

    coroutine_handle<> await_suspend(coroutine_handle<> current) {
        handle.promise().continuation = current;
        return handle;
    }

    void await_resume() {
        if (handle.promise().exception)
            rethrow_exception(handle.promise().exception);
    }

    bool initial_completion() {
        return handle.done() && static_cast<bool>(handle.promise().continuation);
    }

    void resume() override {
        handle.resume();
    }

    Token<pinned<void>> start() {
        return Token(*this);
    }

    void detach() {
        if (handle && handle.done()) {
            handle.destroy();
            handle = nullptr;
        } else if (handle) {
            handle.promise().destroy_on_end = true;
            handle = nullptr;
        }
    }

    void schedule_self(shared_ptr<atomic<int>> counter, shared_ptr<task> self, coroutine_handle<> resume) {
        if (handle) {
            handle.promise().finish_counter = counter;
            handle.promise().continuation = resume;
            tdata->schedule(self);
        }
    }

    pinned<void> then(function<void()> on_completion);

    using Handle = coroutine_handle<promise_type>;
    Handle handle;
};

#include "pinned.t.cpp"
