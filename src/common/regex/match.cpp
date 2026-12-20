#include "match.h"
#include <iostream>

Match::Match(int matches, pcre2_match_data* match_data, string_view target):
matches(matches),
match_data(match_data),
target(target)
{
}

vector<optional<Capture>> Match::get_matches() {
    if (!match_data)
        return {};

    PCRE2_SIZE *ovector = pcre2_get_ovector_pointer(match_data);
    uint32_t pairs = pcre2_get_ovector_count(match_data);

    if (!pairs)
        return {};

    vector<optional<Capture>> captures;

    for (uint32_t i = 1; i < pairs; i++) {
        if (ovector[2 * i] != PCRE2_UNSET || ovector[2 * i + 1] != PCRE2_UNSET) {
            captures.emplace_back(Capture {
                .element = target.subview(ovector[2 * i], ovector[2 * i + 1]),
                .idx_in_target = ovector[2 * i]
            });
        } else {
            captures.emplace_back(nullopt);
        }
    }

    return captures;
}

Match::~Match() {
    pcre2_match_data_free(match_data);
}

Match::Match(Match&& other):
matches(other.matches),
target(other.target) {
    match_data = other.match_data;
    other.match_data = nullptr;
    other.matches = 0;
    other.target = "";
}

Match& Match::operator=(Match&& other) {
    matches = other.matches;
    target = other.target;
    pcre2_match_data_free(match_data);
    match_data = other.match_data;
    other.match_data = nullptr;
    other.matches = 0;
    other.target = "";
    return *this;
}
