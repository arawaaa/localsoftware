#pragma once

#include <list>

#include "defs.h"
#include "file.h"
#include "coroutine/pinned.h"
#include "landing_server.h"
#include "http_interface.h"

using namespace std;

class LandingAccept {
public:
    LandingAccept(File server_file, bool use_tls, const string& base_dir);

    ~LandingAccept();

    pinned<void> start();

private:
    struct sockaddr_in6 client_addr_{};
    socklen_t client_addr_len_ = sizeof(sockaddr_in6);
    bool use_tls_;
    list<optional<pair<AioLandingHTTP, optional<Token<pinned<void>>>>>> servers_;
    HttpInterface* f_serv_ = nullptr;
    File server_file_;
};
