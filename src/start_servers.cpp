#include "start_servers.h"

#include <vector>
#include <memory>

#include <sys/socket.h>

int setup_server_socket(int port) {
    int server_fd;
    struct sockaddr_in6 address{
        .sin6_family = AF_INET6,
        .sin6_port = htons(port),
        .sin6_flowinfo = 0,
        .sin6_addr = IN6ADDR_ANY_INIT,
        .sin6_scope_id = 0
    };
    int opt = 1;

    if ((server_fd = socket(AF_INET6, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        return -1;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt");
        close(server_fd);
        return -1;
    }

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, -1) < 0) {
        perror("listen");
        close(server_fd);
        return -1;
    }
    return server_fd;
}

shared_ptr<File> encapsulate(int port, bool dual_stack = true) {
    int fd = setup_server_socket(port);

    if (fd < 0)
        throw runtime_error("Unable to create fd");

    return make_shared<File>(fd);
}

StartServers::StartServers(const Configuration& config)
    : http_(encapsulate(HTTP_PORT), false, config.http_base),
    https_(encapsulate(HTTPS_PORT), true, config.https_base)
{
}

void StartServers::begin() {
    http_.start().then([] () {
        cerr << "HTTP server error" << endl;
    }).detach();

    https_.start().then([] () {
        cerr << "HTTPS server error" << endl;
    }).detach();
}
