#pragma once

#include "regex/pcre_regex.h"

class RERunner {
public:
    void run_and_display(string pattern, string target);

private:
    void print_list(vector<optional<Capture>> matches, string before = {});
};
