#pragma once
#include <iostreams/tls.hpp>
#include <string>
namespace iostreams
{
    struct ssl_factory
    {
        static tls_context* createClient(const std::string& host);
        static tls_context* createServer();
        static tls_context* createServer(const std::string &cert, const std::string &key);
    };
}
