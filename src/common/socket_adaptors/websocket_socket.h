#pragma once

#include <cstdint>
#include <limits>

#include <boost/beast/http.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/asio/buffer.hpp>

#include "coroutine/pinned.h"
#include "socket_adaptors/readwrite_http.h"
#include "event.h"
#include "defs.h"

using namespace std;

class WBuf : public PtrMgr {
    char* data = nullptr;
public:
    ~WBuf() {
        delete[] data;
    }
    char* getData() {
        return data;
    }

    void setData(size_t len) {
        delete[] data;
        data = new char[len];
    }
};

/**
 * @brief Base implementation for HTTP socket reading using Boost.Beast parsers.
 */
class WebsocketSocket : public Event {
public:
    WebsocketSocket(ReadWriteHTTP& owner);

    pinned<int> write_frame(string& str);
    /**
     * @brief Serializes an HTTP response into the write buffer and starts the write process.
     */
    pinned<int> write_frame(char* buf, size_t len);

    // pinned<bool> read_frame(uint64_t, char** buf);

protected:
    variant<ReadWriteBytes, TLSSocket> socket_;
    char** r_buf_;
    shared_ptr<WBuf> w_buf_ = make_shared<WBuf>();
    size_t w_len_;

    enum OpHeader {
        // OR this with the opcode
        FIN = 0x8 << 4,
        RSV1 = 0x4 << 4,
        RSV2 = 0x2 << 4,
        RSV3 = 0x1 << 4,

        // Opcodes
        Continuation = 0,
        // Non-control frames
        Text = 1,
        Binary = 2,
        // 3-7 reserved for further non-control frames
        NoncontrolExtra1 = 3,
        NoncontrolExtra2,
        NoncontrolExtra3,
        NoncontrolExtra4,
        NoncontrolExtra5,
        // Control Frames
        Close = 8,
        Ping = 9,
        Pong = 10,
        // 11-15 reserved for further control frames
        ControlExtra1 = 11,
        ControlExtra2,
        ControlExtra3,
        ControlExtra4,
        ControlExtra5
    };

    enum Type {
        Header,
        Length1,
        Length2,
        Content
    };
};

