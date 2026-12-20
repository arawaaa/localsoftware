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

void RERunner::print_list(vector<optional<Capture>> matches, string before) {
    for (auto& cap : matches) {
        if (cap.has_value())
            cout << before << (cap.value().element.empty() ? "\x1b[33m(Empty)\x1b[0m" : cap.value().element) << " at " << cap.value().idx_in_target << endl;
        else
            cout << "No Match" << endl;
    }
}
