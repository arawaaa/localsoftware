#pragma once

#include <atomic>
#include <unistd.h>

using namespace std;

struct CBlock {
    atomic<int> rc;
    int fd;

    CBlock(int fd): fd(fd), rc(1) { }
};

/*
 * Abstraction like shared_ptr<FileDescriptor>, so not safe in concurrent
 * calls to member functions. An object should only be used by one thread,
 * but different objects referencing the same ref block can be used by different
 * threads
 */

class File {
public:
    explicit File(int fd);
    
    ~File();

    File(const File& other);

    File& operator=(const File& other);
    
    File(File&& other) noexcept;
    
    File& operator=(File&& other) noexcept;

    int operator()() const;

private:
    CBlock* block;
};
