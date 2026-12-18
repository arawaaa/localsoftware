#include "match.h"

Match::Match(int matches, pcre2_match_data* match_data, string_view target):
matches(matches),
match_data(match_data),
target(target)
{
}

vector<Capture> Match::get_matches() {
    if (!match_data)
        return {};

    PCRE2_SIZE *ovector = pcre2_get_ovector_pointer(match_data);
    uint32_t pairs = pcre2_get_ovector_count(match_data);

    if (!pairs)
        return {};

    vector<Capture> captures;
    stack<Capture*> top_capture;

    for (uint32_t i = 1; i < pairs; i++) {
        while (!top_capture.empty()) {
            auto top = top_capture.top();
            if (ovector[2 * i] >= (top->idx_in_target + top->element.size())) {
                top_capture.pop();
            } else {
                top->captures.push_back(Capture {
                    .element = target.subview(ovector[2 * i], ovector[2 * i + 1] - ovector[2 * i]),
                    .idx_in_target = ovector[2 * i]
                });

                top_capture.push(&top->captures.back());
                break;
            }
        }

        if (top_capture.empty()) {
            captures.push_back(Capture {
                .element = target.subview(ovector[2 * i], ovector[2 * i + 1] - ovector[2 * i]),
                .idx_in_target = ovector[2 * i]
            });

            top_capture.push(&captures.back());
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
    match_data = other.match_data;
    other.match_data = nullptr;
    other.matches = 0;
    other.target = "";
    return *this;
}
