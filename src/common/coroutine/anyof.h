#pragma once

#include <tuple>
#include <memory>
#include <coroutine>

#include "minus_void.h"
#include "pinned.h"

template <typename ...Args>
struct AnyOf {
    tuple<shared_ptr<Args>...> subtasks;
    shared_ptr<atomic<int>> finish_counter;

    AnyOf(Args... tasks): subtasks(make_shared<Args>(std::move(tasks))...), finish_counter(make_shared<atomic<int>>(1)) { }

    bool await_ready() {
        return false;
    }

    void await_suspend(coroutine_handle<> suspended) {
        template for (auto& x : subtasks) {
            x->schedule_self(finish_counter, x, suspended);
        }
    }

    minus_void<0, decltype(declval<Args>().await_resume())...>::var await_resume() {
        return [&]<size_t... Ints>(integer_sequence<size_t, Ints...>) -> minus_void<0, decltype(declval<Args>().await_resume())...>::var {
            template for (constexpr auto&& x : std::array<size_t, sizeof...(Ints)> {Ints...}) {
                if (get<x>(subtasks)->initial_completion()) {
                    if constexpr (is_void_v<decltype(get<x>(subtasks)->await_resume())>) {
                        return idxd<x, void> {};
                    } else {
                        return idxd<x, decltype(get<x>(subtasks)->await_resume())> {
                            .item = get<x>(subtasks)->await_resume()
                        };
                    }
                }
            }
            return sentinel {};
        }(index_sequence_for<Args...> {});
    }
};
