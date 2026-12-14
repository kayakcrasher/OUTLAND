#include "outland/net/LanSocket.hpp"

#if defined(_WIN32)
// Winsock: the same UDP calls with a few different names (closesocket, ioctlsocket) and a
// one-time WSAStartup. Socket handles fit in an int in practice on Windows.
#include <winsock2.h>
#include <ws2tcpip.h>
#elif !defined(__EMSCRIPTEN__)
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#endif

namespace outland::net {

std::string Address::text() const {
    return std::to_string((ip >> 24) & 255) + "." + std::to_string((ip >> 16) & 255) + "." +
           std::to_string((ip >> 8) & 255) + "." + std::to_string(ip & 255) + ":" + std::to_string(port);
}

LanSocket& LanSocket::operator=(LanSocket&& other) noexcept {
    if (this != &other) {
        close();
        fd_ = other.fd_; port_ = other.port_;
        other.fd_ = -1;
    }
    return *this;
}

#if defined(__EMSCRIPTEN__)
bool LanSocket::supported() { return false; }
bool LanSocket::open(std::uint16_t, bool) { return false; }
void LanSocket::close() { fd_ = -1; }
bool LanSocket::send(const Address&, const std::vector<std::uint8_t>&) const { return false; }
bool LanSocket::receive(std::vector<std::uint8_t>&, Address&) const { return false; }
#else
namespace {
#if defined(_WIN32)
using Length = int;
bool started() {
    static const bool ok = [] {WSADATA data; return WSAStartup(MAKEWORD(2, 2), &data) == 0;}();
    return ok;
}
int make_socket() {
    if (!started()) return -1;
    const SOCKET s = ::socket(AF_INET, SOCK_DGRAM, 0);
    return s == INVALID_SOCKET ? -1 : static_cast<int>(s);
}
void close_socket(int fd) { ::closesocket(static_cast<SOCKET>(fd)); }
void non_blocking(int fd) {u_long on = 1; ::ioctlsocket(static_cast<SOCKET>(fd), FIONBIO, &on);}
#else
using Length = socklen_t;
int make_socket() { return ::socket(AF_INET, SOCK_DGRAM, 0); }
void close_socket(int fd) { ::close(fd); }
void non_blocking(int fd) {const int flags = ::fcntl(fd, F_GETFL, 0); ::fcntl(fd, F_SETFL, flags | O_NONBLOCK);}
#endif
}

bool LanSocket::supported() { return true; }

bool LanSocket::open(std::uint16_t port, bool shared) {
    close();
    const int fd = make_socket();
    if (fd < 0) return false;
    const int on = 1;
    const auto* flag = reinterpret_cast<const char*>(&on);
    ::setsockopt(fd, SOL_SOCKET, SO_BROADCAST, flag, sizeof on);
    if (shared) {
        ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, flag, sizeof on);
#ifdef SO_REUSEPORT
        ::setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, flag, sizeof on);
#endif
    }
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(port);
    if (::bind(fd, reinterpret_cast<sockaddr*>(&local), sizeof local) != 0) {close_socket(fd); return false;}
    non_blocking(fd);
    Length length = sizeof local;
    ::getsockname(fd, reinterpret_cast<sockaddr*>(&local), &length);
    fd_ = fd;
    port_ = ntohs(local.sin_port);
    return true;
}

void LanSocket::close() {
    if (fd_ >= 0) close_socket(fd_);
    fd_ = -1;
    port_ = 0;
}

bool LanSocket::send(const Address& to, const std::vector<std::uint8_t>& bytes) const {
    if (fd_ < 0 || bytes.empty()) return false;
    sockaddr_in remote{};
    remote.sin_family = AF_INET;
    remote.sin_addr.s_addr = htonl(to.ip);
    remote.sin_port = htons(to.port);
    const auto sent = ::sendto(fd_, reinterpret_cast<const char*>(bytes.data()), static_cast<int>(bytes.size()), 0,
                               reinterpret_cast<sockaddr*>(&remote), sizeof remote);
    return sent >= 0 && static_cast<std::size_t>(sent) == bytes.size();
}

bool LanSocket::receive(std::vector<std::uint8_t>& bytes, Address& from) const {
    if (fd_ < 0) return false;
    bytes.resize(65536);
    sockaddr_in remote{};
    Length length = sizeof remote;
    const auto got = ::recvfrom(fd_, reinterpret_cast<char*>(bytes.data()), static_cast<int>(bytes.size()), 0,
                                reinterpret_cast<sockaddr*>(&remote), &length);
    if (got <= 0) {bytes.clear(); return false;}
    bytes.resize(static_cast<std::size_t>(got));
    from = {ntohl(remote.sin_addr.s_addr), ntohs(remote.sin_port)};
    return true;
}
#endif

}
