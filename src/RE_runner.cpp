#include "RE_runner.h"
#include <variant>
#include <iostream>

void RERunner::run_and_display(string pattern, string target) {
    Regex re(pattern);
    auto var = re.match(target);

    if (holds_alternative<Error>(var)) {
        cout << "Regex error: " << get<Error>(var).rc << endl;
    } else {
        print_list(get<Match>(var).get_matches());
    }
}

void RERunner::print_list(vector<Capture> matches, string before) {
    for (auto& cap : matches) {
        cout << before << (cap.element.empty() ? "\x1b[33m(Empty)\x1b[0m" : cap.element) << " at " << cap.idx_in_target << endl;
        print_list(cap.captures, before + "\t");
    }
}
