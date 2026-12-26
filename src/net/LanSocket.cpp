#include "outland/net/LanSocket.hpp"

#if defined(_WIN32)
// Winsock: the same UDP calls with a few different names (closesocket, ioctlsocket) and a
// one-time WSAStartup. Socket handles fit in an int in practice on Windows.
#include <winsock2.h>
#include <ws2tcpip.h>
#elif !defined(__EMSCRIPTEN__)
#include <arpa/inet.h>
#include <fcntl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#endif
#include <algorithm>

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
#ifdef OUTLAND_LAN_ONLINE
std::vector<std::uint32_t> LanSocket::subnets() { return {}; }
#endif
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

#ifdef OUTLAND_LAN_ONLINE
std::vector<std::uint32_t> LanSocket::subnets() {
    std::vector<std::uint32_t> out;
    const auto add = [&](std::uint32_t address) {
        if (address != 0 && address != 0xFFFFFFFFU && std::find(out.begin(), out.end(), address) == out.end()) out.push_back(address);
    };
    const int fd = make_socket();
    if (fd < 0) return out;
#if defined(_WIN32)
    INTERFACE_INFO list[32]{};
    DWORD got = 0;
    if (::WSAIoctl(static_cast<SOCKET>(fd), SIO_GET_INTERFACE_LIST, nullptr, 0, list, sizeof list, &got, nullptr, nullptr) == 0)
        for (DWORD i = 0; i < got / sizeof(INTERFACE_INFO); ++i) {
            const auto& it = list[i];
            if (!(it.iiFlags & IFF_UP) || (it.iiFlags & IFF_LOOPBACK) || !(it.iiFlags & IFF_BROADCAST)) continue;
            // (iiBroadcastAddress always says 255.255.255.255: worked out from the address and its mask.)
            add(ntohl(it.iiAddress.AddressIn.sin_addr.s_addr) | ~ntohl(it.iiNetmask.AddressIn.sin_addr.s_addr));
        }
#else
    ifreq list[32]{};
    ifconf all{};
    all.ifc_len = sizeof list;
    all.ifc_req = list;
    if (::ioctl(fd, SIOCGIFCONF, &all) == 0)
        for (std::size_t i = 0; i < static_cast<std::size_t>(all.ifc_len) / sizeof(ifreq); ++i) {
            ifreq it = list[i];
            if (::ioctl(fd, SIOCGIFFLAGS, &it) != 0 || !(it.ifr_flags & IFF_UP) || (it.ifr_flags & IFF_LOOPBACK) || !(it.ifr_flags & IFF_BROADCAST)) continue;
            if (::ioctl(fd, SIOCGIFBRDADDR, &it) == 0 && it.ifr_broadaddr.sa_family == AF_INET)
                add(ntohl(reinterpret_cast<const sockaddr_in*>(&it.ifr_broadaddr)->sin_addr.s_addr));
        }
#endif
    close_socket(fd);
    return out;
}
#endif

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
    // Room for a burst while a frame is late or the world loads (Windows gives 64 KB by itself).
    const int room = 1 << 20;
    ::setsockopt(fd, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char*>(&room), sizeof room);
#ifdef _WIN32
    // Windows reports each datagram a player who left never took as an error on the NEXT read, and
    // receive() took that for "nothing more to read": the others' news then waited, frame after frame.
    constexpr DWORD udp_connreset = 0x9800000C;   // SIO_UDP_CONNRESET, which MinGW's headers lack
    BOOL report = FALSE;
    DWORD got = 0;
    ::WSAIoctl(static_cast<SOCKET>(fd), udp_connreset, &report, sizeof report, nullptr, 0, &got, nullptr, nullptr);
#endif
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
