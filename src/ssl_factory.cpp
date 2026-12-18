#include <iostreams/ssl_factory.hpp>
#include <iostreams/platform.hpp>
#include <ctime>
#include <stdexcept>
using namespace iostreams;

tls_context* ssl_factory::createClient(const std::string& host)
{
    auto* ctx = new tls_context();
    ctx->server = false;
    ctx->host = host;
    ctx->rng_ok = zsec_random_system(&ctx->rng) == ZSEC_OK;
    ctx->clock_ok = zsec_clock_system(&ctx->clock) == ZSEC_OK;
    zsec_trust_store_init(&ctx->trust);
    ctx->has_trust = true;
    (void)zsec_trust_store_load_system(&ctx->trust);
    return ctx;
}

tls_context* ssl_factory::createServer()
{
    auto* ctx = new tls_context();
    ctx->server = true;
    ctx->rng_ok = zsec_random_system(&ctx->rng) == ZSEC_OK;
    ctx->clock_ok = zsec_clock_system(&ctx->clock) == ZSEC_OK;
    if (!ctx->rng_ok)
    {
        delete ctx;
        throw std::runtime_error("failed to create TLS server context: no entropy");
    }
    int64_t now = static_cast<int64_t>(std::time(nullptr));
    int rc = zsec_server_identity_selfsign(&ctx->identity, &ctx->rng, "localhost",
                                           now, now + 365LL * 24 * 60 * 60);
    if (rc != ZSEC_OK)
    {
        delete ctx;
        throw std::runtime_error("failed to create TLS server context: self-signed identity failed");
    }
    ctx->has_identity = true;
    return ctx;
}

tls_context* ssl_factory::createServer(const std::string& cert, const std::string& key)
{
    tls_context* ctx = tls_context_from_pem(cert, key);
    if (!ctx)
        throw std::runtime_error("failed to load TLS certificate or private key");
    return ctx;
}
