#pragma once

#include <tuple>
#include <memory>
#include <coroutine>

#include "minus_void.h"

template <typename ...Args>
struct AllOf {
    tuple<shared_ptr<Args>...> subtasks;
    shared_ptr<atomic<int>> finish_counter;

    AllOf(Args... tasks): subtasks(make_shared<Args>(std::move(tasks))...), finish_counter(make_shared<atomic<int>>(sizeof...(Args))) { }

    bool await_ready() {
        return false;
    }

    void await_suspend(coroutine_handle<> suspended) {
        template for (auto& x : subtasks) {
            x->schedule_self(finish_counter, x, suspended);
        }
    }

    minus_void<0, decltype(declval<Args>().await_resume())...>::type await_resume() {
        return [&]<int... Ints>(integer_sequence<int, Ints...>) -> minus_void<0, decltype(declval<Args>().await_resume())...>::type {
            return {get<Ints>(subtasks)->await_resume()...};
        }(typename minus_void<0, decltype(declval<Args>().await_resume())...>::seq {});
    }
};
