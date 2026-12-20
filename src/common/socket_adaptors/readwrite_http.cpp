#include "socket_adaptors/readwrite_http.h"

#include <memory>
#include <utility>
#include <iostream>

#include <boost/beast/http.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/optional/optional_io.hpp>
#include <variant>

#include "file.h"
#include "defs.h"
#include "exceptions/parser_error.h"

using namespace std;
namespace http = boost::beast::http;

ReadWriteHTTP::ReadWriteHTTP(File file, bool use_ssl)
    : socket_(use_ssl ? variant<ReadWriteBytes, TLSSocket>(in_place_type<TLSSocket>, std::move(file), true) :
        variant<ReadWriteBytes, TLSSocket>(in_place_type<ReadWriteBytes>, std::move(file))
    ),
    tls_enabled_(use_ssl)
{
}

pinned<variant<int, unique_ptr<http::request_parser<http::string_body>>>> ReadWriteHTTP::read_http() {
    parser_ = make_unique<http::request_parser<http::string_body>>();

    try {
        while (!try_parse()) {
            auto mutable_buffer = buffer_->get_buffer().prepare(4096);
            int res;
            if (holds_alternative<TLSSocket>(socket_)) {
                res = co_await get<TLSSocket>(socket_).read((char*)mutable_buffer.data(), 4096, false);
            } else {
                res = co_await get<ReadWriteBytes>(socket_).read(buffer_, mutable_buffer.data(), 4096, false);
            }

            if (res <= 0)
                co_return res;

            if (res > 0) {
                buffer_->get_buffer().commit(res);
            }
        }
    } catch (exception e) {
        co_return -1;
    }

    buffer_->get_buffer().shrink_to_fit();

    co_return std::move(parser_);
}

pinned<int> ReadWriteHTTP::write_http(http::response<http::string_body> res) {
    http::response_serializer<http::string_body> sr{res};
    boost::system::error_code ec;
    shared_ptr<Buffer> buffer = make_shared<Buffer>();
    while (!sr.is_done()) {
        sr.next(ec, [&](auto const&, auto const& src) {
            // Copy from src (ConstBufferSequence) to write_buffer_
            size_t n = boost::asio::buffer_copy(buffer->get_buffer().prepare(boost::asio::buffer_size(src)), src);
            buffer->get_buffer().commit(n);
            sr.consume(n);
        });
        if (ec) break;
    }

    if (buffer->get_buffer().size() == 0) co_return 0;

    if (holds_alternative<TLSSocket>(socket_)) {
        co_return co_await get<TLSSocket>(socket_).write((char*)buffer->get_buffer().data().data(), buffer->get_buffer().size());
    } else {
        co_return co_await get<ReadWriteBytes>(socket_).write(buffer, buffer->get_buffer().data().data(), buffer->get_buffer().size());
    }
}

pinned<void> ReadWriteHTTP::end_session() {
    if (holds_alternative<TLSSocket>(socket_)) {
        co_await get<TLSSocket>(socket_).write((char*)buffer_->get_buffer().data().data(), buffer_->get_buffer().size());
    } else {
        co_await get<ReadWriteBytes>(socket_).write(buffer_, buffer_->get_buffer().data().data(), buffer_->get_buffer().size());
    }
}

bool ReadWriteHTTP::try_parse() {
    boost::system::error_code ec;
    size_t consumed = parser_->put(buffer_->get_buffer().data(), ec);
    buffer_->get_buffer().consume(consumed);

    while (!ec && !parser_->is_done() && buffer_->get_buffer().size()) {
        consumed = parser_->put(buffer_->get_buffer().data(), ec);
        buffer_->get_buffer().consume(consumed);
    }

    if (ec && ec != http::error::need_more)
        throw parser_error(ec);

    return parser_->is_done();
}
