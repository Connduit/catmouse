#pragma once

#include "local_socket.hpp"

namespace arena {

class Simulation;

class LiveTestEndpoint {
public:
    explicit LiveTestEndpoint(std::uint16_t port) : socket_(port) {}
    void poll(Simulation& simulation) const;

private:
    dev::LocalSocket socket_;
};

} // namespace arena
