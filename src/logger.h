#pragma once

#include <string>
#include <ctime>

using namespace std;

class Logger {
    unsigned long long read_bytes(const string& filename);

    void log_entry(time_t ts, int d, int m, int y, int h, unsigned long long tx, unsigned long long rx);

public:
    void start();
};
