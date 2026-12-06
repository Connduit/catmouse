#include "live_test_endpoint.hpp"

#include "simulation.hpp"

#include <chrono>
#include <iostream>
#include <sstream>

namespace arena {
namespace {

void record(const char* field, double original, double modified) {
    using namespace std::chrono;
    const auto timestamp = duration_cast<milliseconds>(system_clock::now().time_since_epoch());
    std::clog << "live-test unix_ms=" << timestamp.count() << " field=" << field
              << " original=" << original << " modified=" << modified << '\n';
}

} // namespace

void LiveTestEndpoint::poll(Simulation& simulation) const {
    // Limit work per frame even if a local client sends requests faster than we can handle them.
    for (int count = 0; count < 8; ++count) {
        const auto packet = socket_.receive();
        if (!packet) {
            return;
        }

        std::istringstream request(packet->text);
        std::string command, extra;
        std::uint64_t sequence{};
        int health{}, rounds{};
        constexpr int fullHealth = Vitality{}.health;
        if (!(request >> command >> sequence >> health >> rounds) || request >> extra ||
            command != "arena-test-v1" || health < -1 || health == 0 || health > fullHealth ||
            rounds < -1 || rounds > Weapon::capacity) {
            continue;
        }
        auto& life = simulation.player_.life;
        auto& weapon = simulation.weapon_;
        // -1 requests observation without a write. Dead players follow normal respawn.
        if (health != -1 && life.alive() && health != life.health) {
            record("player.health", life.health, health);
            life.health = health;
        }
        if (rounds != -1 && life.alive()) {
            if (rounds != weapon.rounds) {
                record("weapon.rounds", weapon.rounds, rounds);
                weapon.rounds = rounds;
            }
            if (weapon.reloadTime > 0) {
                record("weapon.reloadTime", weapon.reloadTime, 0);
                weapon.reloadTime = 0;
            }
        }

        std::ostringstream response;
        response << "arena-state-v1 " << sequence << ' ' << life.health << ' ' << fullHealth
                 << ' ' << weapon.rounds << ' ' << Weapon::capacity << ' ' << weapon.reserve;
        socket_.send(packet->port, response.str());
    }
}

} // namespace arena
