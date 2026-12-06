#include "local_socket.hpp"

#include <atomic>
#include <chrono>
#include <exception>
#include <iostream>
#include <sstream>
#include <syncstream>
#include <thread>

namespace {

struct Controls {
    std::atomic<bool> health{false};
    std::atomic<bool> ammo{false};
    std::atomic<bool> showStatus{false};
};

void run(std::stop_token stop, const arena::dev::LocalSocket& socket,
         std::uint16_t port, Controls& controls) {
    using namespace std::chrono;
    std::uint64_t sequence = 0;
    std::uint64_t lastReply = 0;
    int health{}, fullHealth{}, rounds{}, capacity{}, reserve{};
    auto lastResponse = steady_clock::time_point::min();
    bool connected = false;

    while (!stop.stop_requested()) {
        const auto now = steady_clock::now();
        if (connected && now - lastResponse > seconds(1)) {
            connected = false;
            // Require an explicit new toggle before writing after a disconnect.
            controls.health = false;
            controls.ammo = false;
            std::osyncstream(std::cout) << "Connection lost. Scenarios now off.\n";
        }
        const bool healthOn = controls.health.load();
        const bool ammoOn = controls.ammo.load();
        std::ostringstream request;
        request << "arena-test-v1 " << ++sequence << ' '
                << (connected && healthOn ? fullHealth : -1) << ' '
                << (connected && ammoOn ? capacity : -1);
        socket.send(port, request.str());

        for (int count = 0; count < 8; ++count) {
            const auto packet = socket.receive();
            if (!packet) {
                break;
            }
            if (packet->port != port) {
                continue;
            }
            std::istringstream response(packet->text);
            std::string version;
            std::uint64_t reply{};
            int newHealth{}, maxHealth{}, newRounds{}, maxRounds{}, newReserve{};
            if (!(response >> version >> reply >> newHealth >> maxHealth >> newRounds >>
                  maxRounds >> newReserve) || version != "arena-state-v1" ||
                reply <= lastReply || reply > sequence) {
                continue;
            }
            lastReply = reply;
            lastResponse = now;
            health = newHealth;
            fullHealth = maxHealth;
            rounds = newRounds;
            capacity = maxRounds;
            reserve = newReserve;
            if (!connected) {
                connected = true;
                std::osyncstream(std::cout) << "Connected to ArenaLab on 127.0.0.1:" << port << '\n';
            }
        }

        if (controls.showStatus.exchange(false)) {
            std::osyncstream out(std::cout);
            out << "Infinite health: " << (healthOn ? "ON" : "OFF")
                << " | Infinite ammunition: " << (ammoOn ? "ON" : "OFF");
            if (connected) {
                out << " | HP " << health << '/' << fullHealth
                    << " | Ammo " << rounds << '/' << capacity << " + " << reserve << " reserve\n";
            } else {
                out << " | Waiting for ArenaLab\n";
            }
        }
        std::this_thread::sleep_for(milliseconds(25));
    }
}

} // namespace

int main(int argc, char** argv) {
    try {
        auto port = arena::dev::defaultPort;
        if (argc == 3 && std::string_view(argv[1]) == "--port") {
            port = arena::dev::parsePort(argv[2]);
        } else if (argc != 1) {
            std::cerr << "Usage: ArenaTest [--port PORT]\n";
            return 2;
        }

        const arena::dev::LocalSocket socket(0);
        Controls controls;
        std::cout << "Waiting for ArenaLab on 127.0.0.1:" << port << '\n'
                  << "Commands: health on/off, ammo on/off, status, quit" << std::endl;
        std::jthread worker([&](std::stop_token stop) { run(stop, socket, port, controls); });
        for (std::string command; std::getline(std::cin, command);) {
            if (command == "quit") {
                break;
            }
            if (command == "health on" || command == "health off") {
                controls.health = command == "health on";
            } else if (command == "ammo on" || command == "ammo off") {
                controls.ammo = command == "ammo on";
            } else if (command != "status") {
                std::osyncstream(std::cout) << "Commands: health on/off, ammo on/off, status, quit\n";
                continue;
            }
            controls.showStatus = true;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
