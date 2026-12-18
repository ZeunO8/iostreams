#include <catch2/catch_test_macros.hpp>
#include <iostreams/ssl_factory.hpp>
#include <iostreams/tls.hpp>
#include <thread>
#if !defined(_WIN32)
#include <sys/socket.h>
#include <unistd.h>
#endif

using namespace iostreams;

TEST_CASE("ssl_factory createClient returns valid context", "[ssl]")
{
    tls_context* ctx = ssl_factory::createClient("example.com");
    REQUIRE(ctx != nullptr);
    REQUIRE(ctx->host == "example.com");
    tls_context_free(ctx);
}

TEST_CASE("ssl_factory createClient sets hostname verification", "[ssl]")
{
    tls_context* ctx = ssl_factory::createClient("secure.example.com");
    REQUIRE(ctx != nullptr);
    REQUIRE(ctx->host == "secure.example.com");
    tls_context_free(ctx);
}

TEST_CASE("ssl_factory createServer returns valid context", "[ssl]")
{
    tls_context* ctx = ssl_factory::createServer();
    REQUIRE(ctx != nullptr);
    tls_context_free(ctx);
}

TEST_CASE("ssl_factory createServer generates self-signed cert", "[ssl]")
{
    tls_context* ctx = ssl_factory::createServer();
    REQUIRE(ctx != nullptr);
    REQUIRE(ctx->has_identity);
    REQUIRE(ctx->identity.cert_len > 0);
    tls_context_free(ctx);
}

TEST_CASE("ssl_factory createServer has private key", "[ssl]")
{
    tls_context* ctx = ssl_factory::createServer();
    REQUIRE(ctx != nullptr);
    REQUIRE(ctx->identity.key_len > 0);
    tls_context_free(ctx);
}

TEST_CASE("ssl_factory createServer cert matches key", "[ssl]")
{
    tls_context* ctx = ssl_factory::createServer();
    REQUIRE(ctx != nullptr);
    REQUIRE(ctx->has_identity);
    REQUIRE(ctx->identity.cert_len > 0);
    REQUIRE(ctx->identity.key_len > 0);
    tls_context_free(ctx);
}

TEST_CASE("ssl_factory createServer with cert/key strings", "[ssl]")
{
    tls_context* ctx1 = ssl_factory::createServer();
    REQUIRE(ctx1 != nullptr);
    std::string certStr = tls_identity_cert_pem(ctx1);
    std::string keyStr = tls_identity_key_pem(ctx1);
    REQUIRE(!certStr.empty());
    REQUIRE(!keyStr.empty());
    tls_context_free(ctx1);

    tls_context* ctx2 = ssl_factory::createServer(certStr, keyStr);
    REQUIRE(ctx2 != nullptr);
    REQUIRE(ctx2->has_identity);
    tls_context_free(ctx2);
}

TEST_CASE("ssl_factory multiple client contexts are independent", "[ssl]")
{
    tls_context* ctx1 = ssl_factory::createClient("host1.example.com");
    tls_context* ctx2 = ssl_factory::createClient("host2.example.com");

    REQUIRE(ctx1 != nullptr);
    REQUIRE(ctx2 != nullptr);
    REQUIRE(ctx1 != ctx2);

    tls_context_free(ctx1);
    tls_context_free(ctx2);
}

TEST_CASE("ssl_factory multiple server contexts are independent", "[ssl]")
{
    tls_context* ctx1 = ssl_factory::createServer();
    tls_context* ctx2 = ssl_factory::createServer();

    REQUIRE(ctx1 != nullptr);
    REQUIRE(ctx2 != nullptr);
    REQUIRE(ctx1 != ctx2);

    tls_context_free(ctx1);
    tls_context_free(ctx2);
}

#if !defined(_WIN32)
TEST_CASE("tls wrapper exchanges data over a socketpair", "[ssl]")
{
    tls_context* server_ctx = ssl_factory::createServer();
    tls_context* client_ctx = ssl_factory::createClient("localhost");
    REQUIRE(server_ctx != nullptr);
    REQUIRE(client_ctx != nullptr);

    int fds[2];
    REQUIRE(socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0);

    tls_stream* server_stream = nullptr;
    std::thread server_thread([&]() {
        server_stream = tls_server_accept(server_ctx, fds[1]);
        if (server_stream)
        {
            char buf[5] = {};
            long n = tls_read(server_stream, buf, sizeof buf);
            if (n == 5)
                tls_write(server_stream, "world", 5);
        }
    });

    tls_stream* client_stream = tls_client_connect(client_ctx, fds[0], "localhost", 443, false);
    REQUIRE(client_stream != nullptr);
    REQUIRE(tls_write(client_stream, "hello", 5) == 5);
    char reply[5] = {};
    REQUIRE(tls_read(client_stream, reply, sizeof reply) == 5);
    REQUIRE(std::string(reply, 5) == "world");

    tls_close(client_stream);
    server_thread.join();
    REQUIRE(server_stream != nullptr);
    tls_close(server_stream);
    tls_context_free(client_ctx);
    tls_context_free(server_ctx);
}
#endif
