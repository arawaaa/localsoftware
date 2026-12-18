#pragma once

#include <string>

#include <boost/beast/http.hpp>

#include "coroutine/pinned.h"

using namespace std;
namespace http = boost::beast::http;

class Responderi {
public:
    virtual string get_regex() const = 0;

    virtual pinned<variant<int, http::response<http::string_body>>> resolve(http::request<http::string_body> req);
};

/*
 * Responder "servlet". type Fun's decltype((Fun).operator()) must be contextually convertible to variant<int, http::response>
 * It must also be awaitable (i.e.) pinned<> shared<>
 *
 * TODO add overloads (and appropriate resolve handling) for constricted-regex type inputs, so that we are able to do e.x.
 * (assuming Digits' capture is representable)
 * Responder("/device/" + Digits(variant<zeroplus, oneplus, int>) + "/power",
 *  [] (http::request<http::string_body> req, int id) -> pinned<http::response<http::string_body>> {
 *         return {};
 *  }
 * )
 */

template <typename Fun>
class Responder : public Responderi {
    Fun f;
    string address;

    void escape_str(const string& to_escape, string& to_append) {
        to_append.reserve(to_append.size() + static_cast<size_t>(1.8 * address.size()));
        for (auto& ch : to_escape) {
            if (auto uch = static_cast<char8_t>(ch); uch <= 127) {
                if ((uch >= 0x30 && uch <= 0x39) || (uch >= 0x41 && uch <= 0x5A) || (uch >= 0x61 && uch <= 0x7A)) {
                    to_append.push_back(ch);
                } else {
                    to_append.push_back('\\');
                    to_append.push_back(ch);
                }
            } else {
                to_append.push_back(ch);
            }
        }
    }

public:
    Responder(const string& addr, Fun&& callable): f(std::forward<Fun>(callable)) {
        escape_str(addr, address);
    }

    Responder(Fun&& callable): f(std::forward<Fun>(callable)) {
        address = "*";
    }

    string get_regex() const override { return address; }

    pinned<variant<int, http::response<http::string_body>>> resolve(http::request<http::string_body> req) override {
        co_return co_await f(req);
    }
};
