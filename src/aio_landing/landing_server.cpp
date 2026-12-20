#include "landing_server.h"

#include <boost/beast/http/string_body.hpp>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <variant>

#include "errno.h"
#include "defs.h"
#include "coroutine/branch_wrappers.h"
#include "socket_adaptors/readwrite_http.h"

using namespace std;
using namespace std::chrono_literals;

// TODO Include connection-specific http handling logic here, including keep-alive headers

AioLandingHTTP::AioLandingHTTP(File file, bool enable_tls, HttpInterface* hi, const string& ip)
    : network_(in_place_type<ReadWriteHTTP>, std::move(file), enable_tls),
    addr_(ip),
    http11handler_(hi)
{
}

pinned<int> AioLandingHTTP::start() {
    typedef unique_ptr<http::request_parser<http::string_body>> ptparser;

    auto wait = 30s;
    bool switch_to_ws = false;
    while (!switch_to_ws) {
        auto request = co_await coro_util::any_of(
            get<ReadWriteHTTP>(network_).read_http(), coro_util::timer(wait)
        );

        wait = 300s;

        ptparser ptr = nullptr;
        int err = 0;
        request.visit(overloaded {
            [&] (idxd<0, std::variant<int, ptparser>>& result) {
                if (holds_alternative<int>(result.item)) {
                    err = get<int>(result.item);
                    return;
                }

                ptr = std::move(get<ptparser>(result.item));
            },
            [&] (idxd<1, void>& result) {
                err = -ETIMEDOUT;
            },
            [&] (sentinel& s) {
                err = -99;
            }
        });

        if (!ptr)
            co_return err;

        cout << addr_ << ": " << ptr->get().method_string() << ' ' << ptr->get().target() << endl;

        auto ws_res = check_upgrade(ptr->get());

        if (ws_res) {
            switch_to_ws = true;
            int write_cd = co_await get<ReadWriteHTTP>(network_).write_http(
                ws_res.value());

            if (write_cd <= 0)
                co_return write_cd;

            co_return co_await live_logging();
        }

        auto maybe = http11handler_->service(ptr->get());
        if (!maybe) {
            // close connection
        }

        int write_cd = co_await get<ReadWriteHTTP>(network_).write_http(
            get<1>(co_await maybe.value()));

        if (write_cd <= 0)
            co_return write_cd;
    }

    co_return 0;
}

optional<http::response<http::string_body>> AioLandingHTTP::check_upgrade(parser_rt& req) {
    if (req.method() != http::verb::get)
        return nullopt;

    auto conn = req.find("Connection");
    auto upgr = req.find("Upgrade");
    if (conn == req.end() || upgr == req.end() ||
        conn->value() != "Upgrade" || upgr->value() != "websocket")
        return nullopt;

    auto key = req.find("Sec-WebSocket-Key");
    auto version = req.find("Sec-WebSocket-Version");
    if (key == req.end() || version == req.end() || version->value() != "13")
        return nullopt;

    string combined = string(key->value()) + GUID;
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1(reinterpret_cast<const unsigned char*>(combined.c_str()), combined.length(), hash);
    string accept_key = base64_encode(hash, SHA_DIGEST_LENGTH);

    http::response<http::string_body> res{http::status::switching_protocols, req.version()};
    res.set(http::field::connection, "Upgrade");
    res.set(http::field::upgrade, "websocket");
    res.set(http::field::sec_websocket_accept, accept_key);
    res.prepare_payload();

    return res;
}

pinned<int> AioLandingHTTP::live_logging() {
    log_.open(LOG_FILE);

    {
        ReadWriteHTTP http = std::move(get<ReadWriteHTTP>(network_));
        network_.emplace<WebsocketSocket>(http);
    }

    auto suc = co_await send_stored();
    if (suc)
        co_return suc.value();

    co_return co_await realtime_speed();
}

pinned<optional<int>> AioLandingHTTP::send_stored() {
    std::string line;
    int count = 0;
    std::string chunk_data;

    while (std::getline(log_, line)) {
        long long ts; int d, m, y, h; unsigned long long tx, rx;
        if (sscanf(line.c_str(), "[%lld] %d/%d/%d %d %llu %llu", &ts, &d, &m, &y, &h, &tx, &rx) == 7) {
            LogRecord rec = {(uint64_t)ts, (uint64_t)tx, (uint64_t)rx, (uint32_t)h};

            chunk_data.append(reinterpret_cast<const char*>(&rec), sizeof(rec));
            count++;
        } else {
            co_return nullopt;
        }

        if (!(count % 15)) {
            if (int written; (written = co_await get<WebsocketSocket>(network_).write_frame(chunk_data)) <= 0)
                co_return written;

            chunk_data.clear();
        }
    }

    if (int res; !chunk_data.empty() && (res = co_await get<WebsocketSocket>(network_).write_frame(chunk_data)) <= 0)
        co_return res;

    if (int res; (res = co_await get<WebsocketSocket>(network_).write_frame((char*)marker, sizeof(marker))) <= 0)
        co_return res;

    co_return nullopt;
}

pinned<int> AioLandingHTTP::realtime_speed() {
    while (true) {
        uint64_t rx, tx;
        {
            std::lock_guard<std::mutex> lock(speed_mutex);
            rx = static_cast<uint64_t>(global_rx_speed);
            tx = static_cast<uint64_t>(global_tx_speed);
        }

        chrono::zoned_time now_time {chrono::current_zone(), chrono::system_clock::now()};
        chrono::hh_mm_ss now_hms(now_time.get_sys_time() - chrono::floor<chrono::days>(now_time.get_sys_time()));

        LogRecord rec {
            .timestamp = static_cast<uint64_t>(now_time.get_sys_time().time_since_epoch().count()),
            .tx_bytes = tx,
            .rx_bytes = rx,
            .hour = static_cast<uint32_t>(now_hms.hours().count())
        };

        auto [bw] = co_await coro_util::all_of(
            get<WebsocketSocket>(network_).write_frame((char*)&rec, sizeof(rec)), coro_util::timer(1s));

        if (bw <= 0)
            co_return bw;
    }
}
