#pragma once

#include <string>
#include <variant>

#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>

#include "match.h"

using namespace std;

struct Error {
    int rc;
};

// UTF-8 regex
class Regex {
    pcre2_code *re = nullptr;
public:
    Regex(const string& pattern);

    Regex();

    ~Regex();

    Regex(Regex&& other);

    Regex& operator=(Regex&& other);

    variant<Match, Error> match(const string_view& view);
};
