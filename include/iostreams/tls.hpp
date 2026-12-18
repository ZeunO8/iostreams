#pragma once
#include <zsec/zsec_io.h>
#include <string>
#include <utility>

namespace iostreams
{
    struct tls_context
    {
        bool server = false;
        std::string host;
        zsec_server_identity identity{};
        bool has_identity = false;
        zsec_trust_store trust{};
        bool has_trust = false;
        zsec_random rng{};
        zsec_clock clock{};
        bool rng_ok = false;
        bool clock_ok = false;
    };

    struct tls_stream
    {
        bool server = false;
        int fd = -1;
        zsec_transport xport{};
        zsec_client client{};
        zsec_server server_conn{};
        bool closed = false;
    };

    tls_stream* tls_client_connect(tls_context* ctx, int fd, const std::string& host, int port, bool verify);
    tls_stream* tls_server_accept(tls_context* ctx, int fd);
    long tls_read(tls_stream* s, void* buf, size_t n);
    long tls_write(tls_stream* s, const void* buf, size_t n);
    void tls_close(tls_stream* s);
    void tls_context_free(tls_context* ctx);
    std::string tls_identity_cert_pem(const tls_context* ctx);
    std::string tls_identity_key_pem(const tls_context* ctx);
    tls_context* tls_context_from_pem(const std::string& cert, const std::string& key);
}
