#include "readwrite_bytes.h"

#include <cstdint>
#include <utility>

#include "coroutine/branch_wrappers.h"
#include "defs.h"

using namespace std;

ReadWriteBytes::ReadWriteBytes(File file): tcp_(std::move(file)) {
}

pinned<int> ReadWriteBytes::read(shared_ptr<PtrMgr> ptr_lifetime, void* buf, size_t len, bool read_all) {
    int read_total_processed = 0;

    while (read_total_processed < len && (read_all || !read_total_processed)) {
        int res = co_await coro_util::c_wp(std::move(ptr_lifetime), io_uring_prep_recv, tcp_(),
                                           (char*)buf + read_total_processed, len - read_total_processed, 0);

        if (res <= 0)
            co_return res;

        read_total_processed += res;
    }

    co_return read_total_processed;
}

pinned<int> ReadWriteBytes::write(shared_ptr<PtrMgr> ptr_lifetime, void* buf, size_t len) {
    int write_total_processed = 0;

    while (write_total_processed < len) {
        int res = co_await coro_util::c_wp(std::move(ptr_lifetime), io_uring_prep_send, tcp_(),
                                           (char*)buf + write_total_processed, len - write_total_processed, MSG_NOSIGNAL);

        if (res <= 0)
            co_return res;

        write_total_processed += res;
    }

    co_return write_total_processed;
}

pinned<void> ReadWriteBytes::close_connection() {
    co_await coro_util::c(io_uring_prep_shutdown, tcp_(), SHUT_RDWR);
    co_return;
}
