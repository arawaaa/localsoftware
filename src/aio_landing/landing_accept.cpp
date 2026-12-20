#include "landing_accept.h"

#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <optional>

#include "coroutine/branch_wrappers.h"
#include "fileserver.h"

using namespace std;

LandingAccept::LandingAccept(File server_file, bool use_tls, const string& base_dir)
    : use_tls_(use_tls),
    server_file_(std::move(server_file))
{
    f_serv_ = new Fileserver(base_dir);
    f_serv_->initialize();
}

LandingAccept::~LandingAccept() {
    delete f_serv_;
}

pinned<void> LandingAccept::start() {
    while (true) {
        client_addr_len_ = sizeof(sockaddr_in6);
        int connection = co_await coro_util::c(
            io_uring_prep_accept,
            server_file_(),
            reinterpret_cast<struct sockaddr*>(&client_addr_),
            &client_addr_len_,
            0);

        if (connection <= 0) {
            // TODO Fork-join container in localsoftware.cpp, with per-result handling decisions
            // can be cancel-all or wait for remaining completions
            co_return;
        }
        auto client_file = File{connection};

        char ip_str[INET6_ADDRSTRLEN];
        inet_ntop(AF_INET6, &(client_addr_.sin6_addr), ip_str, INET6_ADDRSTRLEN);

        cout << "[LANDING" << (use_tls_ ? " TLS" : "") << "] Accept with [" << ip_str << "]:"
                << (client_addr_.sin6_port) << endl;


        auto it = find(servers_.begin(), servers_.end(), nullopt);

        size_t loc;

        if (it == servers_.end()) {
            // How do you in-place construct a deeply nested vector element. Very ugly!?
            servers_.emplace_back(in_place, piecewise_construct,
                                  forward_as_tuple(std::move(client_file), use_tls_, f_serv_, ip_str),
                                  forward_as_tuple(nullopt));
            it = --servers_.end();
        } else {
            it->emplace(piecewise_construct,
                        forward_as_tuple(std::move(client_file), use_tls_, f_serv_, ip_str),
                        forward_as_tuple(nullopt));
        }

        auto& [server, _] = it->value();
        // auto res = co_await AnyOf(server.start());
        auto task = server.start().then([it](int return_code) -> void {
            cout << "Connection Closed" << endl;
            *it = nullopt;
        }).start();

        if (*it) {
            it->value().second = std::move(task);
        }
    }
}
