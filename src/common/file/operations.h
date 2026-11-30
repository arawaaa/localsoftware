#pragma once

#include <string>

#include "coroutine/pinned.h"
#include "event.h"

using namespace std;

class FileOperations : public Event {
public:
    static pinned<string> read_all(string& filename);
};
