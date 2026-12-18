#pragma once
#include "tcp_iostream.hpp"
namespace iostreams
{
	struct tcp_client : iostreams::streams::tcp_iostream
	{
	public:
		tcp_client(const std::string& host, int port, tls_context* tls_ctx = 0, bool verifyCerts = true);
		~tcp_client();

	private:
		std::pair<int, tls_stream*> connect(const std::string& host, int port, tls_context* tls_ctx, bool verifyCerts);
		tls_context* tls_ctx = 0;
	};
}
