#pragma once

#include "allof.h"
#include "anyof.h"
#include "pinned.h"
#include "time_readiness.h"
#include "readiness.h"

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

    template <typename... Args, typename... FnArgs>
    static pinned<int> c(void(*liburing)(io_uring_sqe*, Args...), FnArgs... args) {
        auto f = [args..., liburing](io_uring_sqe* sqe) mutable {
            liburing(sqe, args...);
        };

        co_return co_await readiness_api_awaitable(f);
    }

    template <typename... Args, typename... FnArgs>
    static pinned<int> c_wp(shared_ptr<PtrMgr> lifetime, void(*liburing)(io_uring_sqe*, Args...), FnArgs... args) {
        auto f = [args..., liburing](io_uring_sqe* sqe) mutable {
            liburing(sqe, args...);
        };

        co_return co_await readiness_api_awaitable(std::move(lifetime), f);
    }
};
