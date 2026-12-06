#include "local_socket.hpp"

#ifdef _WIN32
#include <winsock2.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#endif

#include <charconv>
#include <stdexcept>

namespace arena::dev {
namespace {

#ifdef _WIN32
using Handle = SOCKET;
using AddressLength = int;
constexpr Handle invalid = INVALID_SOCKET;

void closeSocket(Handle socket) { closesocket(socket); }

bool setNonBlocking(Handle socket) {
    u_long enabled = 1;
    return ioctlsocket(socket, FIONBIO, &enabled) == 0;
}
#else
using Handle = int;
using AddressLength = socklen_t;
constexpr Handle invalid = -1;

void closeSocket(Handle socket) { close(socket); }

bool setNonBlocking(Handle socket) {
    const int flags = fcntl(socket, F_GETFL);
    return flags >= 0 && fcntl(socket, F_SETFL, flags | O_NONBLOCK) == 0;
}
#endif

sockaddr_in loopback(std::uint16_t port) {
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return address;
}

} // namespace

std::uint16_t parsePort(std::string_view text) {
    std::uint16_t port{};
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, port);
    if (result.ec != std::errc{} || result.ptr != end || port == 0) {
        throw std::runtime_error("Expected a port number from 1 to 65535");
    }
    return port;
}

LocalSocket::LocalSocket(std::uint16_t port) {
#ifdef _WIN32
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        throw std::runtime_error("Could not initialize Winsock");
    }
#endif
    const Handle socket = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    const auto address = loopback(port);
#ifdef _WIN32
    // Prevent another Windows process from sharing the game's listening port.
    const BOOL exclusive = TRUE;
    const bool configured = socket != invalid &&
        setsockopt(socket, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
                   reinterpret_cast<const char*>(&exclusive), sizeof(exclusive)) == 0;
#else
    const bool configured = socket != invalid;
#endif
    if (!configured || !setNonBlocking(socket) ||
        bind(socket, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
        if (socket != invalid) {
            closeSocket(socket);
        }
#ifdef _WIN32
        WSACleanup();
#endif
        throw std::runtime_error("Could not bind ArenaLab test socket on 127.0.0.1:" +
                                 std::to_string(port));
    }
    socket_ = static_cast<std::uintptr_t>(socket);
}

LocalSocket::~LocalSocket() {
    closeSocket(static_cast<Handle>(socket_));
#ifdef _WIN32
    WSACleanup();
#endif
}

bool LocalSocket::send(std::uint16_t port, std::string_view text) const {
    const auto address = loopback(port);
    return sendto(static_cast<Handle>(socket_), text.data(), static_cast<int>(text.size()), 0,
                  reinterpret_cast<const sockaddr*>(&address), sizeof(address)) ==
           static_cast<int>(text.size());
}

std::optional<Datagram> LocalSocket::receive() const {
    char buffer[256];
    sockaddr_in sender{};
    AddressLength length = sizeof(sender);
    const auto received = recvfrom(static_cast<Handle>(socket_), buffer, sizeof(buffer), 0,
                                   reinterpret_cast<sockaddr*>(&sender), &length);
    if (received <= 0 || received == sizeof(buffer) ||
        sender.sin_addr.s_addr != htonl(INADDR_LOOPBACK)) {
        return std::nullopt;
    }
    return Datagram{ntohs(sender.sin_port), std::string(buffer, received)};
}

} // namespace arena::dev
