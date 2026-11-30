#include "readiness.h"

#include <functional>

#include "thread_data.h"

extern thread_local ThreadData* tdata;

readiness_api_awaitable::readiness_api_awaitable(function<void(io_uring_sqe*)> sfunc)
{
    submit_func = sfunc;
}

readiness_api_awaitable::readiness_api_awaitable(shared_ptr<PtrMgr> lifetime, function<void(io_uring_sqe*)> sfunc) {
    ptr_lifetime = std::move(lifetime);
    submit_func = sfunc;
}

readiness_api_awaitable::readiness_api_awaitable(readiness_api_awaitable&& other)
    : id(other.id), data(other.data)
{
    other.data = nullptr;
}

readiness_api_awaitable& readiness_api_awaitable::operator=(readiness_api_awaitable&& other) {
    // Get rid of this handle
    if (data)
        data->co_deregister(id);

    id = other.id;
    data = other.data;

    return *this;
}

readiness_api_awaitable::~readiness_api_awaitable() {
    if (data) {
        data->co_deregister(id);
    }
}

void readiness_api_awaitable::await_suspend(coroutine_handle<> handle) {
    data = tdata;
    id = data->co_register(submit_func, handle, std::move(ptr_lifetime));
    // data will be valid until destruction of this object
    // TODO if has been a while, thread will resume, and we will throw in the resume function

    // Fall off end, no coroutine to transfer to. Go to parent coroutine or per thread dispatcher
}

int readiness_api_awaitable::await_resume() {
    return data->co_result(id);
}
