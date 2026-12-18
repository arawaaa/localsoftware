#pragma once

#include <exception>
#include <string>
#include <format>

using namespace std;

class regex_construct : public exception {
    string message;
public:
    regex_construct(string error, int offset, string pattern) {
        message = format("Regex compile (offset {}): {} \n Regex: {}", offset, error, pattern);
    }

    const char* what() {
        return message.c_str();
    }
};
