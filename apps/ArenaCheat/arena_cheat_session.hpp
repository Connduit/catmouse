#pragma once

#include "security_harness.hpp"

namespace arena {

struct ScenarioState {
    int health, fullHealth, rounds, capacity, reserve;
};

class ArenaCheatSession {
public:
    explicit ArenaCheatSession(std::ostream& log);

    void advance(double seconds);
    ScenarioState state() const;
    bool infiniteHealth() const { return harness_.infiniteHealth(); }
    bool infiniteAmmo() const { return harness_.infiniteAmmo(); }
    void toggleHealth() { harness_.setInfiniteHealth(!infiniteHealth()); }
    void toggleAmmo() { harness_.setInfiniteAmmo(!infiniteAmmo()); }

private:
    Simulation simulation_;
    SecurityHarness harness_;
    double accumulator_{};
};

} // namespace arena
