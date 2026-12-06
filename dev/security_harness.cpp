#include "security_harness.hpp"

#include <chrono>
#include <ostream>

namespace arena {

void SecurityHarness::tick(Simulation& simulation, const Command& command) {
    restore(simulation);
    simulation.tick(command);
    restore(simulation);
}

void SecurityHarness::restore(Simulation& simulation) {
    Vitality& life = simulation.player_.life;
    constexpr int fullHealth = Vitality{}.health;
    if (infiniteHealth_ && life.alive() && life.health != fullHealth) {
        record("player.health", life.health, fullHealth);
        life.health = fullHealth;
    }

    if (infiniteAmmo_) {
        Weapon& weapon = simulation.weapon_;
        if (weapon.rounds != Weapon::capacity) {
            record("weapon.rounds", weapon.rounds, Weapon::capacity);
            weapon.rounds = Weapon::capacity;
        }
        if (weapon.reloadTime > 0) {
            record("weapon.reloadTime", weapon.reloadTime, 0);
            weapon.reloadTime = 0;
        }
    }
}

void SecurityHarness::record(const char* field, double original, double modified) {
    using namespace std::chrono;
    const auto timestamp = duration_cast<milliseconds>(system_clock::now().time_since_epoch());
    log_ << "security-test unix_ms=" << timestamp.count() << " field=" << field
         << " original=" << original << " modified=" << modified << '\n';
}

} // namespace arena
