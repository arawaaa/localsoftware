#pragma once

#include <filesystem>

#include "http_interface.h"
#include "coroutine/pinned.h"

namespace fs = std::filesystem;

class Fileserver : public HttpInterface {
    fs::path base_path_;

    fs::path assure_path(string& target) const;

    http::response<http::string_body> error_response(
        const http::request<http::string_body>& req,
        http::status status,
        const string& message) const;

    vector<pair<http::field, string>> get_response_headers(const http::request<http::string_body>& req) const;

    static http::response<http::string_body> prepare_response(
        const vector<pair<http::field, string>>& headers,
        http::status status,
        const string& body = {},
        unsigned version = 11) {
        http::response<http::string_body> res{status, version};
        for (const auto& [field, value] : headers) {
            res.set(field, value);
        }
        res.body() = body;
        res.prepare_payload();
        return res;
    }

    static string get_mime_type(const fs::path& path) {
        auto ext = path.extension().string();
        if (ext == ".html" || ext == ".htm") return "text/html";
        if (ext == ".css") return "text/css";
        if (ext == ".js") return "application/javascript";
        if (ext == ".json") return "application/json";
        if (ext == ".png") return "image/png";
        if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
        if (ext == ".gif") return "image/gif";
        if (ext == ".svg") return "image/svg+xml";
        if (ext == ".txt") return "text/plain";
        if (ext == ".pdf") return "application/pdf";
        return "application/octet-stream";
    }
public:
    Fileserver(const string& base_dir, string name = {});

    void initialize() override;

    pinned<http::response<http::string_body>> handle_request(const http::request<http::string_body>& req) const;
};
