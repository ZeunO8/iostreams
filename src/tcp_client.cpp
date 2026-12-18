#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#endif
#include <iostreams/tcp_streambuf.hpp>
#include <iostreams/tcp_client.hpp>
#include <iostreams/socket_init.hpp>
#include <iostreams/string_is_ipv4.hpp>
#include <iostreams/resolve_host_or_ip_to_ip.hpp>
using namespace iostreams;
tcp_client::tcp_client(const std::string &host, int port, tls_context *tls_ctx, bool verifyCerts) :
	tcp_iostream(connect(host, port, tls_ctx, verifyCerts)),
	tls_ctx(tls_ctx)
{}
tcp_client::~tcp_client()
{
	if (tls_ctx)
	{
		tls_context_free(tls_ctx);
	}
}
std::pair<int, tls_stream *> tcp_client::connect(const std::string &host, int port, tls_context *tls_ctx, bool verifyCerts)
{
	std::string ip = resolve_host_or_ip_to_ip(host);
	socket_init::initialize();
	int fd = socket(AF_INET, SOCK_STREAM, 0);
	sockaddr_in server_addr{};
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(port);
#if defined(__linux__) || defined(__APPLE__) || defined(MACOS) || defined(IOS)
	if (inet_pton(AF_INET, ip.c_str(), &server_addr.sin_addr) <= 0)
#elif defined(_WIN32)
	if (InetPtonA(AF_INET, ip.c_str(), &server_addr.sin_addr) <= 0)
#endif
	{
		throw std::runtime_error("Invalid address/Address not supported!");
	}

	int result = ::connect(fd, (sockaddr *)&server_addr, sizeof(server_addr));
	if (result < 0)
	{
#if defined(_WIN32)
		int err = WSAGetLastError();
		if (err == WSAEWOULDBLOCK || err == WSAEINPROGRESS)
		{
#else
		if (errno == EINPROGRESS)
		{
#endif
			fd_set writefds;
			FD_ZERO(&writefds);
			FD_SET(fd, &writefds);

			timeval tv;
			tv.tv_sec = 15;
			tv.tv_usec = 0;

			int sel = select(fd + 1, nullptr, &writefds, nullptr, &tv);
			if (sel > 0 && FD_ISSET(fd, &writefds))
			{
				int so_error = 0;
				socklen_t len = sizeof(so_error);
				getsockopt(fd, SOL_SOCKET, SO_ERROR, (char *)&so_error, &len);
				if (so_error == 0)
				{
				}
				else
				{
					throw std::runtime_error("Connection failed with socket error");
				}
			}
			else if (sel == 0)
			{
				throw std::runtime_error("Connection timed out");
			}
			else
			{
				throw std::runtime_error("Select failed");
			}
		}
		else
		{
			throw std::runtime_error("Connection failed immediately");
		}
	}
	tls_stream *tls = nullptr;
	if (tls_ctx)
	{
		tls = tls_client_connect(tls_ctx, fd, host, port, verifyCerts);
		if (!tls)
		{
#if defined(_WIN32)
			closesocket(fd);
#else
			::close(fd);
#endif
			throw std::runtime_error("TLS connection failed");
		}
	}
	return {fd, tls};
}
