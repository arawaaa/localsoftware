#pragma once

#include <string>

#include "coroutine/pinned.h"

using namespace std;

class FileOperations {
public:
    static pinned<string> read_all(const string& filename);
};
