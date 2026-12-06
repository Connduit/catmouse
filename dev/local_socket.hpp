#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace arena::dev {

inline constexpr std::uint16_t defaultPort = 43851;
std::uint16_t parsePort(std::string_view text);

struct Datagram {
    std::uint16_t port;
    std::string text;
};

class LocalSocket {
public:
    // Port zero requests an ephemeral loopback port.
    explicit LocalSocket(std::uint16_t port);
    ~LocalSocket();
    LocalSocket(const LocalSocket&) = delete;
    LocalSocket& operator=(const LocalSocket&) = delete;

    bool send(std::uint16_t port, std::string_view text) const;
    std::optional<Datagram> receive() const;

private:
    std::uintptr_t socket_;
};

} // namespace arena::dev
