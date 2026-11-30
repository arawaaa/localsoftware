#pragma once

#include "allof.h"
#include "anyof.h"
#include "pinned.h"
#include "time_readiness.h"

struct coro_util {
    template <typename ...Ts>
    static pinned<typename minus_void<0, decltype(declval<Ts>().await_resume())...>::type>
    all_of(Ts&&... tasks) {
        co_return co_await AllOf(std::forward<Ts>(tasks)...);
    }

    template <typename ...Ts>
    static pinned<typename minus_void<0, decltype(declval<Ts>().await_resume())...>::var>
    any_of(Ts&&... tasks) {
        co_return co_await AnyOf(std::forward<Ts>(tasks)...);
    }

    static pinned<void> timer(chrono::seconds s) {
        co_await readiness_time_awaitable(s);
    }
};
