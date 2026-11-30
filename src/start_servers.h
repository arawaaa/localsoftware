#pragma once

#include "aio_landing/landing_accept.h"

#include "root.h"

struct Configuration {
    string http_base;
    string https_base;
};

class StartServers : public RootNode {
    LandingAccept http_, https_;
public:
    static constexpr int HTTP_PORT = 80, HTTPS_PORT = 443;

    StartServers(const Configuration& config);

    void begin() override;
};
