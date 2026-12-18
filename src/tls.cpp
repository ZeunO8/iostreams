#include <iostreams/tls.hpp>
#include <iostreams/platform.hpp>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <stdexcept>

using namespace iostreams;

static long fd_read(void* ctx, void* buf, size_t n)
{
    int fd = *static_cast<int*>(ctx);
    int r = static_cast<int>(recv(fd, static_cast<char*>(buf), static_cast<int>(n), 0));
    return r < 0 ? -1 : static_cast<long>(r);
}

static long fd_write(void* ctx, const void* buf, size_t n)
{
    int fd = *static_cast<int*>(ctx);
    int r = static_cast<int>(send(fd, static_cast<const char*>(buf), static_cast<int>(n), 0));
    return r < 0 ? -1 : static_cast<long>(r);
}

static std::string temp_pem_path(const char* tag)
{
    static std::atomic<unsigned> counter{0};
    auto dir = std::filesystem::temp_directory_path();
    auto name = std::string("iostreams_") + tag + "_" + std::to_string(++counter) + ".pem";
    return (dir / name).string();
}

static void write_text(const std::string& path, const std::string& text)
{
    std::ofstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot write temporary TLS file");
    f.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!f) throw std::runtime_error("cannot write temporary TLS file");
}

static std::string read_text(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot read temporary TLS file");
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

tls_stream* iostreams::tls_client_connect(tls_context* ctx, int fd, const std::string& host, int port, bool verify)
{
    if (!ctx || ctx->server) return nullptr;
    auto* s = new tls_stream();
    s->server = false;
    s->fd = fd;
    s->xport.read = fd_read;
    s->xport.write = fd_write;
    s->xport.ctx = &s->fd;

    std::string port_str = std::to_string(port);
    zsec_client_config cfg{};
    cfg.host = host.c_str();
    cfg.port = port_str.c_str();
    cfg.rng = ctx->rng_ok ? &ctx->rng : nullptr;
    cfg.clock = ctx->clock_ok ? &ctx->clock : nullptr;
    cfg.trust = &ctx->trust;
    cfg.xport = &s->xport;
    cfg.skip_verify = !verify;

    int rc = zsec_client_connect(&s->client, &cfg);
    if (rc != ZSEC_OK)
    {
        delete s;
        return nullptr;
    }
    return s;
}

tls_stream* iostreams::tls_server_accept(tls_context* ctx, int fd)
{
    if (!ctx || !ctx->server || !ctx->has_identity) return nullptr;
    auto* s = new tls_stream();
    s->server = true;
    s->fd = fd;
    s->xport.read = fd_read;
    s->xport.write = fd_write;
    s->xport.ctx = &s->fd;

    zsec_server_config cfg{};
    cfg.identity = &ctx->identity;
    cfg.rng = ctx->rng_ok ? &ctx->rng : nullptr;
    cfg.xport = &s->xport;

    int rc = zsec_server_accept(&s->server_conn, &cfg);
    if (rc != ZSEC_OK)
    {
        delete s;
        return nullptr;
    }
    return s;
}

long iostreams::tls_read(tls_stream* s, void* buf, size_t n)
{
    if (!s || s->closed) return 0;
    return s->server ? zsec_server_read(&s->server_conn, buf, n)
                     : zsec_client_read(&s->client, buf, n);
}

long iostreams::tls_write(tls_stream* s, const void* buf, size_t n)
{
    if (!s || s->closed) return -1;
    return s->server ? zsec_server_write(&s->server_conn, buf, n)
                     : zsec_client_write(&s->client, buf, n);
}

void iostreams::tls_close(tls_stream* s)
{
    if (!s) return;
    if (!s->closed)
    {
        if (s->server) zsec_server_close(&s->server_conn);
        else zsec_client_close(&s->client);
        s->closed = true;
    }
    delete s;
}

void iostreams::tls_context_free(tls_context* ctx)
{
    if (!ctx) return;
    if (ctx->has_identity)
    {
        zsec_server_identity_wipe(&ctx->identity);
        ctx->has_identity = false;
    }
    if (ctx->has_trust)
    {
        zsec_trust_store_free(&ctx->trust);
        ctx->has_trust = false;
    }
    delete ctx;
}

std::string iostreams::tls_identity_cert_pem(const tls_context* ctx)
{
    if (!ctx || !ctx->has_identity) return {};
    std::string cert = temp_pem_path("cert");
    std::string key = temp_pem_path("key");
    int rc = zsec_server_identity_save(&ctx->identity, cert.c_str(), key.c_str());
    if (rc != ZSEC_OK) return {};
    std::string out = read_text(cert);
    std::error_code ec;
    std::filesystem::remove(cert, ec);
    std::filesystem::remove(key, ec);
    return out;
}

std::string iostreams::tls_identity_key_pem(const tls_context* ctx)
{
    if (!ctx || !ctx->has_identity) return {};
    std::string cert = temp_pem_path("cert");
    std::string key = temp_pem_path("key");
    int rc = zsec_server_identity_save(&ctx->identity, cert.c_str(), key.c_str());
    if (rc != ZSEC_OK) return {};
    std::string out = read_text(key);
    std::error_code ec;
    std::filesystem::remove(cert, ec);
    std::filesystem::remove(key, ec);
    return out;
}

tls_context* iostreams::tls_context_from_pem(const std::string& cert, const std::string& key)
{
    std::string cert_path = temp_pem_path("cert");
    std::string key_path = temp_pem_path("key");
    try
    {
        write_text(cert_path, cert);
        write_text(key_path, key);
        std::filesystem::permissions(key_path,
            std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
            std::filesystem::perm_options::replace);
        auto* ctx = new tls_context();
        ctx->server = true;
        ctx->rng_ok = zsec_random_system(&ctx->rng) == ZSEC_OK;
        ctx->clock_ok = zsec_clock_system(&ctx->clock) == ZSEC_OK;
        int rc = zsec_server_identity_load(&ctx->identity, cert_path.c_str(), key_path.c_str());
        std::error_code ec;
        std::filesystem::remove(cert_path, ec);
        std::filesystem::remove(key_path, ec);
        if (rc != ZSEC_OK)
        {
            delete ctx;
            return nullptr;
        }
        ctx->has_identity = true;
        return ctx;
    }
    catch (...)
    {
        std::error_code ec;
        std::filesystem::remove(cert_path, ec);
        std::filesystem::remove(key_path, ec);
        return nullptr;
    }
}
