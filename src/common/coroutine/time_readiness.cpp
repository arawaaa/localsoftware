#include "time_readiness.h"

#include <functional>

#include "thread_data.h"

extern thread_local ThreadData* tdata;

readiness_time_awaitable::readiness_time_awaitable(chrono::seconds sec): pause(sec)
{
}

readiness_time_awaitable::readiness_time_awaitable(readiness_time_awaitable&& other)
    : id(other.id), data(other.data), pause(other.pause)
{
    other.data = nullptr;
}

readiness_time_awaitable& readiness_time_awaitable::operator=(readiness_time_awaitable&& other) {
    // Get rid of this handle
    if (data)
        data->co_deregister_time(id);

    id = other.id;
    data = other.data;

    return *this;
}

readiness_time_awaitable::~readiness_time_awaitable() {
    if (data)
        data->co_deregister_time(id);
}

void readiness_time_awaitable::await_suspend(coroutine_handle<> handle) {
    data = tdata;
    id = data->co_time(pause, handle);
}

void readiness_time_awaitable::await_resume() {
}
