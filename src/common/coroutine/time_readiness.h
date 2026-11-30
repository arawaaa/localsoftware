#pragma once

#include <coroutine>
#include <optional>
#include <chrono>

#include "async_thread_shared.h"

class ThreadData;

/*
 * NOTE: Single awaiter only
 *
 * Class for awaiting io_uring completions
 *
 * The awaitable must not be destroyed while it is in use!
 */
struct readiness_time_awaitable {
    uint64_t id;
    ThreadData* data = nullptr;
    chrono::seconds pause;

    readiness_time_awaitable(chrono::seconds sec);

    readiness_time_awaitable(readiness_time_awaitable& other) = delete;
    readiness_time_awaitable& operator=(readiness_time_awaitable& other) = delete;

    // TODO Moved-from object should be considered invalid.
    readiness_time_awaitable(readiness_time_awaitable&& other);

    readiness_time_awaitable& operator=(readiness_time_awaitable&& other);

    ~readiness_time_awaitable();

    bool await_ready() { return false; }

    void await_suspend(coroutine_handle<> handle);

    void await_resume();
};
