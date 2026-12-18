#include <iostream>
#include <thread>

#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <liburing.h>

#include <openssl/sha.h>
#include <CLI/CLI.hpp>

#include "RE_runner.h"
#include "start_servers.h"
#include "async_handler.h"
#include "logger.h"

using namespace std;

void server_func() {
    // Initialize io_uring
    auto& instance = AsyncHandler::self(1);

#ifndef ISLOCAL
    Configuration conf {
        .http_base = "/srv/landing",
        .https_base = "/srv/landing"
    };
#else
    Configuration conf {
        .http_base = "local/landing",
        .https_base = "local/landing"
    };
#endif

    StartServers init(conf);

    instance.root_node(&init);
    instance.start();
}

int main(int argc, char** argv) {
    if (argc == 0)
        return 1;

    CLI::App ls("localsoftware: an io-uring web-server, proxy, and more. With --util-{regex}");
    argv = ls.ensure_utf8(argv);

    optional<array<string, 2>> str;
    ls.add_option("--util-regex", str, "Regular Expression pattern & target");

    CLI11_PARSE(ls, argc, argv);

    if (str) {
        RERunner r;
        r.run_and_display(str.value()[0], str.value()[1]);
        return 0;
    }

    cout << "        /             /-------    localsoftware: an io-uring web-server, proxy, and more" << endl
         << "       /            /             © Arnav Rawat, GPLv3" << endl
         << "      /           /               " << endl
         << "     /              /             handmade - github.com/arawaaa/localsoftware" << endl
         << "    /                 /-------/   " << endl
         << "   /                           /  " << endl
         << "  /                             / " << endl
         << " /                            /   " << endl
         << "/-----------        -------/      util-{regex} available, for arguments: --help" << endl
         << "Landing Server (HTTP, HTTPS): "
            << StartServers::HTTP_PORT << ", " << StartServers::HTTPS_PORT << endl;
    
    // Start io_uring event loop threads
    thread server_t(server_func);
    server_t.detach();

    // Start Logging
    // TODO Move this to the io_uring event loop too
    Logger log;
    log.start();

    return 0;
}
