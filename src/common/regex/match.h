#pragma once

#include <vector>
#include <string_view>
#include <stack>

#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>

using namespace std;

struct Capture {
    string_view element;
    size_t idx_in_target;
};

class Match {
    int matches;
    pcre2_match_data * match_data;
    string_view target;

public:
    vector<optional<Capture>> get_matches();

    Match(Match& other) = delete;
    Match& operator=(Match& other) = delete;

    Match(Match&& other);

    Match& operator=(Match&& other);

    ~Match();

    friend class Regex;
private:
    Match(int matches, pcre2_match_data* match_data, string_view target);

};
