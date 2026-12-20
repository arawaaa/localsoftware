#include "operations.h"

#include "exceptions/file_read_error.h"
#include "coroutine/branch_wrappers.h"

#include <fcntl.h>
#include <sys/stat.h>

pinned<string> FileOperations::read_all(const string& filename) {
    class StatBuf : public PtrMgr {
    public:
        string name;
        string body;
        struct statx statbuf;
    };
    shared_ptr<StatBuf> info = make_shared<StatBuf>();

    info->name = filename;

    // TODO We can use a different override for this function that only ensures info->name until submission
    int cd = co_await coro_util::c_wp(info, io_uring_prep_open, info->name.data(), O_CLOEXEC, O_RDONLY);

    if (cd == -ENOENT)
        co_return string {};

    int fd = cd;

    // Use descriptor instead
    cd = co_await coro_util::c_wp(info, io_uring_prep_statx, fd, info->name.c_str(), AT_EMPTY_PATH, STATX_SIZE, &info->statbuf);

    if (cd < 0)
        throw file_read_error("statx()", make_error_code(errc(-cd)));

    size_t filesize = info->statbuf.stx_size;
    info->body.resize(filesize);

    cd = co_await coro_util::c_wp(info, io_uring_prep_read, fd, info->body.data(), filesize, 0);

    if (cd < 0)
        throw file_read_error("read()", make_error_code(errc(-cd)));

    info->body.resize(cd);
    co_await coro_util::c(io_uring_prep_close, fd);
    co_return info->body;
}
