#include "arena_test_session.hpp"

#include <algorithm>

namespace arena {

ArenaTestSession::ArenaTestSession(std::ostream& log) : harness_(log) {
    // Use the same approach and elevated aim as the standalone lab scenario.
    for (int step = 0; step < 185; ++step) {
        simulation_.tick({.forward = 1, .sprint = true});
    }
    simulation_.tick({.pitchDelta = 1.0f});
}

void ArenaTestSession::advance(double seconds) {
    accumulator_ += std::min(seconds, 0.1);
    while (accumulator_ >= Simulation::tickSeconds) {
        harness_.tick(simulation_, {.fire = true});
        accumulator_ -= Simulation::tickSeconds;
    }
}

ScenarioState ArenaTestSession::state() const {
    const Weapon& weapon = simulation_.weapon();
    return {simulation_.player().life.health, Vitality{}.health,
            weapon.rounds, Weapon::capacity, weapon.reserve};
}

} // namespace arena
