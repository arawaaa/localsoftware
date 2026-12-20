#include "pcre_regex.h"

#include "exceptions/regex_error.h"
#include <cstring>
#include <iostream>

Regex::Regex(const string& pattern) {
    int errcode = 0;
    PCRE2_SIZE offset = 0;
    re = pcre2_compile(reinterpret_cast<PCRE2_SPTR>(pattern.c_str()), pattern.size(), 0, &errcode, &offset, nullptr);

    if (!re) {
        string msg;
        msg.resize(256);
        int len = pcre2_get_error_message(errcode, reinterpret_cast<PCRE2_UCHAR*>(msg.data()), msg.size());
        msg.resize(len);
        throw regex_construct(msg, offset, pattern);
    }
}

Regex::Regex () {
    int errcode = 0;
    PCRE2_SIZE offset = 0;
    const char* empty_nocap = "^(?:.*)$";
    re = pcre2_compile(reinterpret_cast<PCRE2_SPTR>(empty_nocap), strlen(empty_nocap), 0, &errcode, &offset, nullptr);
}

Regex::~Regex() {
    pcre2_code_free(re);
}

Regex::Regex(Regex&& other) {
    re = other.re;
    other.re = nullptr;
}

Regex& Regex::operator=(Regex&& other) {
    pcre2_code_free(re);
    re = other.re;
    other.re = nullptr;
    return *this;
}

variant<Match, Error> Regex::match(const string_view& view) {
    auto* dat = pcre2_match_data_create_from_pattern(re, nullptr);
    if (!dat)
        throw runtime_error("Regex not constructed");

    int rc = pcre2_match(
        re,
        reinterpret_cast<PCRE2_SPTR>(view.data()),
        view.size(),
        0,
        /* PCRE2_PARTIAL_SOFT */0 ,
        dat,
        nullptr);

    if (rc <= 0) {
        pcre2_match_data_free(dat);
        return Error {.rc = rc};
    }

    return Match(rc, dat, view);
}
