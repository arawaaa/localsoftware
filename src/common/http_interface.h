#pragma once

#include <vector>
#include <string>
#include <unordered_map>

#include <boost/beast/http.hpp>

#include "coroutine/pinned.h"
#include "regex/pcre_regex.h"
#include "responder.h"

using namespace std;
namespace http = boost::beast::http;

/*
 * REST (stateless) http handler interface. For stateful handling, use the overload for a connection-specific variable
 */

struct RespRegex {
    vector<unique_ptr<Responderi>> responders;
    string regex;
    Regex engine;
    unordered_map<size_t, size_t> translation;
};

class HttpInterface {
    unordered_map<http::verb, RespRegex> op_handler;

    void construct_regex(http::verb v);

public:
    HttpInterface();

    virtual ~HttpInterface() = default;

    optional<pinned<variant<int, http::response<http::string_body>>>> service(http::request<http::string_body>& body);

    template <http::verb v, typename Fun>
    void add(const string& addr, Fun&& callable) {
        op_handler[v].responders.emplace_back(make_unique<Responder<Fun>>(addr, std::forward<Fun>(callable)));
        construct_regex(v);
    }

    template <http::verb v, typename Fun>
    void add(Fun&& callable) {
        op_handler[v].responders.emplace_back(make_unique<Responder<Fun>>(std::forward<Fun>(callable)));
        construct_regex(v);
    }

    template <http::verb v, typename Class, typename Fun>
        requires (is_class_v<Class>)
    void add(const string& addr, Class clas, Fun&& funptr) {
        op_handler[v].responders.emplace_back(
            make_unique<Responder<decltype(std::bind_front(funptr, clas))>>(
                addr, std::bind_front(funptr, clas)));
        construct_regex(v);
    }

    template <http::verb v, typename Class, typename Fun>
        requires (is_class_v<Class>)
    void add(Class* clas, Fun&& funptr) {
        op_handler[v].responders.emplace_back(
            make_unique<Responder<decltype(std::bind_front(funptr, clas))>>(
                std::bind_front(funptr, clas)));
        construct_regex(v);
    }

    virtual void initialize() = 0;

protected:

};
