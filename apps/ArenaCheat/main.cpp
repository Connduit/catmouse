#include "security_harness.hpp"

#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    arena::Simulation simulation;
    arena::SecurityHarness harness(std::clog);

    for (int index = 1; index < argc; ++index) {
        const std::string_view option = argv[index];
        if (option == "--infinite-health") {
            harness.setInfiniteHealth(true);
        } else if (option == "--infinite-ammo") {
            harness.setInfiniteAmmo(true);
        } else {
            std::cerr << "Usage: ArenaLabSecurityLab [--infinite-health] [--infinite-ammo]\n";
            return option == "--help" ? 0 : 2;
        }
    }

    std::cout << "Infinite health: " << (harness.infiniteHealth() ? "ON" : "OFF") << '\n'
              << "Infinite ammunition: " << (harness.infiniteAmmo() ? "ON" : "OFF") << '\n';

    // Move into bot range, then fire above the bots to keep incoming damage reproducible.
    for (int step = 0; step < 185; ++step) {
        harness.tick(simulation, {.forward = 1, .sprint = true});
    }
    harness.tick(simulation, {.pitchDelta = 1.0f});
    for (int step = 0; step < 1200; ++step) {
        harness.tick(simulation, {.fire = true});
    }

    std::cout << "Final health: " << simulation.player().life.health << '\n'
              << "Final ammunition: " << simulation.weapon().rounds
              << " / " << simulation.weapon().reserve << '\n';
}
