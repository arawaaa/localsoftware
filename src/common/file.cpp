#include "file.h"

#include <unistd.h>

#include "coroutine/branch_wrappers.h"

File::File(int fd) {
    block = new CBlock(fd);
}

File::~File() {
    if (block && !(--block->rc)) {
        coro_util::c(io_uring_prep_close, block->fd).start();
        delete block;
    }
}

File::File(const File& other) {
    block = other.block;
    if (block)
        ++block->rc;
}

File& File::operator=(const File& other) {
    if (block && !(--block->rc)) {
        coro_util::c(io_uring_prep_close, block->fd).start();
        delete block;
    }

    block = other.block;
    if (block)
        ++block->rc;

    return *this;
}

File::File(File&& other) noexcept {
    block = other.block;
    other.block = nullptr;
}

File& File::operator=(File&& other) noexcept {
    if (block && !(--block->rc)) {
        coro_util::c(io_uring_prep_close, block->fd).start();
        delete block;
    }

    block = other.block;
    other.block = nullptr;

    return *this;
}

int File::operator()() const {
    if (!block)
        throw runtime_error("FD not available");

    return block->fd;
}
