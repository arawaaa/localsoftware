#include "websocket_socket.h"

#include <cstdint>
#include <limits>

#include <boost/beast/http.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/asio/buffer.hpp>
#include <variant>

#include "readwrite_bytes.h"
#include "event.h"
#include "tls_socket.h"
#include "defs.h"

using namespace std;

WebsocketSocket::WebsocketSocket(ReadWriteHTTP& owner)
    : Event(owner.files_), socket_(std::move(owner.socket_))
{ // Take ownership of sockets
}

pinned<int> WebsocketSocket::write_frame(string& str) {
    return write_frame(str.data(), str.size());
}

pinned<int> WebsocketSocket::write_frame(char* buf, size_t len) {
    w_len_ = 2 + (len > 125 ? (len > numeric_limits<uint16_t>::max() ? 8 : 2): 0) + len;
    w_buf_->setData(w_len_);
    auto buffer = w_buf_->getData();
    buffer[0] = OpHeader::FIN | OpHeader::Binary;
    size_t idx = 2;
    if (len <= 125) {
        buffer[1] = (0x0 << 7) | len;
    } else if (len <= numeric_limits<uint16_t>::max()) {
        buffer[1] = (0x0 << 7) | 0x7E;
        // Big endian format
        buffer[2] = len >> 8 & 0xFF;
        buffer[3] = len & 0xFF;
        idx = 4;
    } else {
        buffer[1] = (0x0 << 7) | 0x7F;
        buffer[2] = 0;
        buffer[3] = 0;
        buffer[4] = 0;
        buffer[5] = 0;
        buffer[6] = len >> 24 & 0xFF;
        buffer[7] = len >> 16 & 0xFF;
        buffer[8] = len >> 8 & 0xFF;
        buffer[9] = len & 0xFF;
        idx = 10;
    }

    memcpy(buffer + idx, buf, len);

    if (holds_alternative<ReadWriteBytes>(socket_)) {
        co_return co_await get<ReadWriteBytes>(socket_).write(w_buf_, buffer, w_len_) > 0;
    } else {
        co_return co_await get<TLSSocket>(socket_).write(buffer, w_len_) > 0;
    }
}

// CallResponse WebsocketSocket::read_frame(uint64_t, char** buf) {
//     // TODO implement
//     r_buf_ = buf;
//     return {"Websocket Read", true, nullopt, OP_HINT_READ};
// }

