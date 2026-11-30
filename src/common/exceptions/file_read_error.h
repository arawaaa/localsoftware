#pragma once

#include <boost/system/error_code.hpp>
#include <exception>
#include <system_error>
#include <string>

using namespace std;

class file_read_error : public exception {
    string message;
public:
    file_read_error(const string& step, error_code ec) {
        message = "Error reading file: on " + step + ": " + ec.message();
    }

    const char* what() {
        return message.c_str();
    }
};
