#include <iostreams/tcp_iostream.hpp>
using namespace iostreams::streams;
tcp_istream::tcp_istream(const std::pair<int, iostreams::tls_stream*>& fd_tls_pair) : std::istream(&buf), buf(fd_tls_pair) {}
bool tcp_istream::close()
{
    return buf.close();
}
tcp_ostream::tcp_ostream(const std::pair<int, iostreams::tls_stream*>& fd_tls_pair) : std::ostream(&buf), buf(fd_tls_pair) {}
bool tcp_ostream::close()
{
    return buf.close();
}
tcp_iostream::tcp_iostream(const std::pair<int, iostreams::tls_stream*>& fd_tls_pair) : std::iostream(&buf), buf(fd_tls_pair) {}
bool tcp_iostream::close()
{
    return buf.close();
}
