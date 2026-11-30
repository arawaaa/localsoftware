#pragma once

#include <liburing.h>
#include <string>
#include <list>
#include <cstdint>
#include <typeindex>
#include <variant>
#include <utility>
#include <set>
#include <iostream>
#include <unordered_set>
#include <unordered_map>

#include <oneapi/tbb.h>

using namespace std;

class Event;

class PtrMgr {
public:
    PtrMgr() { };

    virtual ~PtrMgr() { };
};

// Types passed within a variant to the user data in IoUring calls

struct Timer {
    uint64_t id;
};

struct TimerUpdate {
    uint64_t timer_id;
    bool remove;
};

struct CoEvent {
    uint64_t id;
    shared_ptr<PtrMgr> lft;
};

struct IoUringAttached {
    std::variant<Timer, /*TimerUpdate,*/ CoEvent> data;
};
