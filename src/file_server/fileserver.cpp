#include "fileserver.h"

#include "coroutine/branch_wrappers.h"
#include "file/operations.h"

fs::path Fileserver::assure_path(string& target) const {
    fs::path request_path = base_path_;
    // Append the target, removing the leading slash to make it relative to base_path_
    if (!target.empty() && target[0] == '/') {
        request_path /= target.substr(1);
    } else {
        request_path /= target;
    }

    // Default to index.html if a directory is requested
    if (fs::is_directory(request_path)) {
        request_path /= "index.html";
    }

    fs::path canonical_path = fs::canonical(request_path);

    // Ensure the canonical path starts with the base path
    auto base_str = base_path_.string();
    auto canonical_str = canonical_path.string();

    if (canonical_str.size() < base_str.size() || canonical_str.compare(0, base_str.size(), base_str) != 0)
        throw runtime_error{"Invalid path accessed"};

    return canonical_path;
}

http::response<http::string_body> Fileserver::error_response(
    const http::request<http::string_body>& req,
    http::status status,
    const string& message) const {
    auto headers = get_response_headers(req);
    headers.emplace_back(http::field::content_type, "text/plain");
    return prepare_response(headers, status, message);
    // TODO Logging errors
}

vector<pair<http::field, string>> Fileserver::get_response_headers(const http::request<http::string_body>& req) const {
    vector<pair<http::field, string>> headers;
    headers.push_back({http::field::server, "AIO-Landing"});
    if (auto it = req.find(http::field::connection); it != req.end()) {
        headers.push_back({http::field::connection, it->value()});
    }
    return headers;
}

Fileserver::Fileserver(const string& base_dir, string name) {
    base_path_ = fs::canonical(base_dir);
}

void Fileserver::initialize() {
    add<http::verb::get>("/login", [](http::request<http::string_body>& req)
            -> pinned<http::response<http::string_body>> {
        http::response<http::string_body> res{http::status::ok, 11};
        res.body() = "Ok brah";
        res.prepare_payload();
        co_return res;
    });

    add<http::verb::get>(this, &Fileserver::handle_request);
}

pinned<http::response<http::string_body>> Fileserver::handle_request(const http::request<http::string_body>& req) const {
    string target = string(req.target());
    fs::path canonical_path;

    try {
        canonical_path = assure_path(target);

        string body = co_await FileOperations::read_all(canonical_path.string());

        auto headers = get_response_headers(req);
        headers.emplace_back(http::field::content_type, get_mime_type(canonical_path));

        co_return prepare_response(headers, http::status::ok, std::move(body));
    } catch (const exception& e) {
        // File not found or other filesystem error
        co_return error_response(req, http::status::not_found, "Not Found");
    }
}
