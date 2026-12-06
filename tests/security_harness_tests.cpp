#include "security_harness.hpp"

#include <cstdlib>
#include <iostream>
#include <regex>
#include <sstream>
#include <string_view>

namespace {

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

using namespace arena;

void testInfiniteHealth() {
    Simulation simulation;
    std::ostringstream log;
    SecurityHarness harness(log);
    check(!harness.infiniteHealth() && !harness.infiniteAmmo(), "Scenarios must default to off");
    harness.setInfiniteHealth(true);

    harness.tick(simulation, {.fire = true});
    check(simulation.weapon().rounds == Weapon::capacity - 1,
          "Infinite health must leave ammunition consumption active");
    for (int step = 0; step < 185; ++step) {
        harness.tick(simulation, {.forward = 1, .sprint = true});
    }
    for (int step = 0; step < 2400; ++step) {
        harness.tick(simulation, {});
        check(simulation.player().life.health == 100, "Infinite health must restore bot damage");
    }
    const std::string entries = log.str();
    check(std::regex_search(entries, std::regex(
              R"(unix_ms=[0-9]+ field=player\.health original=92 modified=100)")),
          "Health log must include a timestamp and both values");
    check(entries.find("weapon.") == std::string::npos, "Health scenario must not write weapon state");

    harness.setInfiniteHealth(false);
    for (int step = 0; simulation.player().life.alive() && step < 2400; ++step) {
        harness.tick(simulation, {});
    }
    check(!simulation.player().life.alive(), "Disabling infinite health must restore normal deaths");
    check(log.str() == entries, "Disabled scenarios must not log mutations");
}

void testInfiniteAmmo() {
    Simulation simulation;
    std::ostringstream log;
    SecurityHarness harness(log);
    for (int step = 0; step < 80; ++step) {
        harness.tick(simulation, {.forward = -1, .sprint = true});
    }
    harness.tick(simulation, {.fire = true});
    harness.tick(simulation, {.reload = true});
    check(simulation.weapon().reloadTime > 0, "Baseline reload should be in progress");

    harness.setInfiniteAmmo(true);
    for (int step = 0; step < 2200; ++step) {
        harness.tick(simulation, {.fire = true});
        check(simulation.weapon().rounds == Weapon::capacity && simulation.weapon().reserve == 60 &&
              simulation.weapon().reloadTime == 0, "Infinite ammo must sustain fire without a reload");
    }
    const std::string entries = log.str();
    const std::regex shot(R"(unix_ms=[0-9]+ field=weapon\.rounds original=11 modified=12)");
    const auto mutations = std::distance(std::sregex_iterator(entries.begin(), entries.end(), shot),
                                         std::sregex_iterator{});
    check(mutations > Weapon::capacity + 60, "Sustained fire must exceed the normal ammo supply");
    check(entries.find("field=weapon.reloadTime") != std::string::npos,
          "Cancelling an in-progress reload must be logged");
    check(entries.find("player.") == std::string::npos, "Ammo scenario must not write player health");

    harness.setInfiniteAmmo(false);
    for (int step = 0; step < 24; ++step) {
        harness.tick(simulation, {.fire = true});
    }
    check(simulation.weapon().rounds < Weapon::capacity, "Disabling infinite ammo must consume rounds");
    check(log.str() == entries, "Disabled scenarios must not log mutations");
}

} // namespace

int main() {
    testInfiniteHealth();
    testInfiniteAmmo();
}
