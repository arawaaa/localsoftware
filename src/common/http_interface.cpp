#include "http_interface.h"

#include <algorithm>

#include "responder.h"

void HttpInterface::construct_regex(http::verb v) {
    string new_regex = "^(?:";
    bool added = false;
    size_t pos = 0;
    size_t i = 0;

    for (auto [i, ptr] : views::enumerate(op_handler[v].responders)) {
        if (added) {
            new_regex += "|";
        }

        auto [reg, num] = ptr->get_regex();
        new_regex += "(" + reg + ")";

        op_handler[v].translation[pos] = i;
        ptr->set_regex_pos(pos);
        pos += num + 1;

        added = true;
    }
    new_regex += ")$";

    op_handler[v].regex = new_regex;
    op_handler[v].engine = Regex(op_handler[v].regex);
}

HttpInterface::HttpInterface() {
}


optional<pinned<variant<int, http::response<http::string_body>>>> HttpInterface::service(http::request<http::string_body>& body) {
    auto target = body.target();
    auto method = body.method();

    auto result = op_handler[method].engine.match(target);

    if (holds_alternative<Error>(result)) {
        return nullopt;
    } else {
        auto& matches = get<Match>(result);
        vector<optional<Capture>> captures = matches.get_matches();
        auto iter = find_if_not(captures.begin(), captures.end(), [] (optional<Capture>& oc) {
            return oc == nullopt;
        });

        if (iter == captures.end())
            return nullopt;

        size_t pos = iter - captures.begin();
        size_t responder = op_handler[method].translation[pos];
        return op_handler[method].responders[responder]->resolve(body);
    }
}
