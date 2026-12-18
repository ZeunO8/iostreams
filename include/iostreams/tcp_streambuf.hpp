#pragma once
#include <streambuf>
#include <vector>
#include "platform.hpp"
#include "tls.hpp"
namespace iostreams::streams
{
	struct socket_wait_result
	{
		bool readable = false;
		bool writable = false;
		bool excepted = false;
	};

	class tcp_streambuf : public std::streambuf
	{
	public:
		bool ctx_fd_closed = false;
		bool connection_closed = false;
		bool stream_empty = true;
		bool is_async = false;

		std::streamoff write_pos = 0;
		std::streamoff read_pos = 0;
		std::streamoff write_length = 0;
		std::streamoff read_length = 0;

		explicit tcp_streambuf(const std::pair<int, iostreams::tls_stream *> &fd_tls_pair);

		~tcp_streambuf();

	protected:
		std::streamsize xsgetn(char *s, std::streamsize n) override;

		std::streamsize xsputn(const char *s, std::streamsize n) override;

		pos_type seekoff(off_type off, std::ios_base::seekdir dir,
						 std::ios_base::openmode which) override;

		pos_type seekpos(pos_type sp, std::ios_base::openmode which) override;

	private:
#if defined(_WIN32)
		using SocketIdentifier = SOCKET;
#elif defined(__linux__) || defined(__APPLE__) || defined(MACOS) || defined(IOS)
		using SocketIdentifier = int;
#endif
		SocketIdentifier fd;
		std::vector<char> gbuffer;
		std::vector<char> pbuffer;
		iostreams::tls_stream *tls;

	public:
		socket_wait_result wait_for_socket(int timeout_ms, bool want_read, bool want_write);
		bool wait_readable(int timeout_ms);
		bool wait_writable(int timeout_ms);
		int bytes_available();
		int send_buffer_free();

		bool close();

		static bool close_socket(int);
	};
}
