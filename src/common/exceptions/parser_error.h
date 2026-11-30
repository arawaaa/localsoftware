#pragma once

#include <boost/system/error_code.hpp>
#include <exception>
#include <string>

using namespace std;

class parser_error : public exception {
    string message;
public:
    parser_error(boost::system::error_code ec) {
        message = "HTTP Parse Error: " + ec.message();
    }

    const char* what() {
        return message.c_str();
    }
};
