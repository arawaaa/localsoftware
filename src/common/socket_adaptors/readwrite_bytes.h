#pragma once

#include "file.h"
#include "defs.h"
#include "coroutine/pinned.h"

using namespace std;

class ReadWriteBytes {
    File tcp_;
public:
    ReadWriteBytes(File file);

    pinned<int> read(shared_ptr<PtrMgr> ptr_lifetime, void* buf, size_t len, bool read_all = true);

    pinned<int> write(shared_ptr<PtrMgr> ptr_lifetime, void* buf, size_t len);

    pinned<void> close_connection();
};
