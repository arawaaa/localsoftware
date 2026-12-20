#pragma once

#include "pinned.h"

template <typename T>
pinned<T>::pinned(promise_type& promise) {
    handle = Handle::from_promise(promise);
}

template <typename T>
pinned<T>::pinned(pinned&& other) {
    handle = other.handle;
    other.handle = nullptr;
}

template <typename T>
pinned<T>& pinned<T>::operator=(pinned&& other) {
    handle = other.handle;
    other.handle = nullptr;
    return *this;
}

template <typename T>
pinned<T>::~pinned() {
    if (handle)
        handle.destroy();
}

template <typename T>
bool pinned<T>::await_ready() {
    return false;
}

template <typename T>
coroutine_handle<> pinned<T>::await_suspend(coroutine_handle<> current) {
    handle.promise().continuation = current;
    return handle;
}

template <typename T>
T pinned<T>::await_resume() {
    if (handle.promise().exception)
        rethrow_exception(handle.promise().exception);

    return std::move(handle.promise().return_obj.value());
}

template <typename T>
bool pinned<T>::initial_completion() {
    return handle.done() && static_cast<bool>(handle.promise().continuation);
}

template <typename T>
void pinned<T>::resume() {
    handle.resume();
}

template <typename T>
Token<pinned<T>> pinned<T>::start() {
    return Token(*this);
}

template <typename T>
void pinned<T>::detach() {
    if (handle && handle.done()) {
        handle.destroy();
        handle = nullptr;
    } else if (handle) {
        handle.promise().destroy_on_end = true;
        handle = nullptr;
    }
}

template <typename T>
void pinned<T>::schedule_self(shared_ptr<atomic<int>> counter, shared_ptr<task> self, coroutine_handle<> resume) {
    if (handle) {
        handle.promise().finish_counter = counter;
        handle.promise().continuation = resume;
        tdata->schedule(self);
    }
}

template <typename T>
pinned<void> pinned<T>::then(function<void(T)> on_completion) {
    auto task = [](function<void(T)> completion_cb, pinned<T> task) mutable -> pinned<void> {
        completion_cb(co_await task);
    }(std::move(on_completion), std::move(*this));

    return task;
}
