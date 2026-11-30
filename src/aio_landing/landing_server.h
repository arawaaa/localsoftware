#pragma once

#include <coroutine>
#include <boost/beast/http/string_body.hpp>

#include "event.h"
#include "defs.h"
#include "http_manager.h"
#include "readwrite_http.h"
#include "socket_adaptors/websocket_socket.h"
#include "coroutine/pinned.h"

extern const std::string LOG_FILE;
extern double global_rx_speed;
extern double global_tx_speed;
extern std::mutex speed_mutex;
using namespace std;

struct __attribute__((packed)) LogRecord {
    uint64_t timestamp;
    uint64_t tx_bytes;
    uint64_t rx_bytes;
    uint32_t hour;
};

class AioLandingHTTP : public Event {
    template<class... Ts>
    struct overloaded : Ts... { using Ts::operator()...; };
public:
    AioLandingHTTP(vector<shared_ptr<File>> file, bool enable_tls, const HTTPManager* http_manager);

    pinned<int> start();

private:

    typedef http::request_parser<http::string_body>::value_type parser_rt ;
    optional<http::response<http::string_body>> check_upgrade(parser_rt& req);

    pinned<int> live_logging();

    pinned<optional<int>> send_stored();

    pinned<int> realtime_speed();

    void handle_request(boost::beast::http::request_parser<boost::beast::http::string_body>::value_type& req);

    void handle_response();

    static string base64_encode(const unsigned char *data, size_t input_length) {
        const char encoding_table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        const int mod_table[] = {0, 2, 1};
        size_t output_length = 4 * ((input_length + 2) / 3);
        string encoded_data(output_length, '\0');

        for (size_t i = 0, j = 0; i < input_length;) {
            uint32_t octet_a = i < input_length ? data[i++] : 0;
            uint32_t octet_b = i < input_length ? data[i++] : 0;
            uint32_t octet_c = i < input_length ? data[i++] : 0;

            uint32_t triple = (octet_a << 0x10) + (octet_b << 0x08) + octet_c;

            encoded_data[j++] = encoding_table[(triple >> 3 * 6) & 0x3F];
            encoded_data[j++] = encoding_table[(triple >> 2 * 6) & 0x3F];
            encoded_data[j++] = encoding_table[(triple >> 1 * 6) & 0x3F];
            encoded_data[j++] = encoding_table[(triple >> 0 * 6) & 0x3F];
        }

        for (int i = 0; i < mod_table[input_length % 3]; i++)
            encoded_data[output_length - 1 - i] = '=';

        return encoded_data;
    }

    ifstream log_;
    variant<ReadWriteHTTP, WebsocketSocket> network_;
    static constexpr __kernel_timespec ts = {.tv_sec = 180, .tv_nsec=0};
    bool op_read_;
    const HTTPManager* http_manager_;
    uint64_t timer_ = 0;
    int return_code_;

    static constexpr char const* GUID = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    static constexpr uint64_t marker[3] = {0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL};
};
