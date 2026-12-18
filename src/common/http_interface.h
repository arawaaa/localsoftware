#pragma once

#include <vector>
#include <string>

#include <boost/beast/http.hpp>

#include "coroutine/pinned.h"

using namespace std;
namespace http = boost::beast::http;

/*
 * REST (stateless) http handler interface. For stateful handling, use the overload for a connection-specific variable
 */

class HttpInterface {

public:
    optional<pinned<void>> service(http::request<http::string_body>& body);

    void register(vector<)

    virtual void initialize() = 0;

protected:

};
