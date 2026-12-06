#pragma once

#include "simulation.hpp"

#include <iosfwd>

namespace arena {

class SecurityHarness {
public:
    explicit SecurityHarness(std::ostream& log) : log_(log) {}

    void setInfiniteHealth(bool enabled) { infiniteHealth_ = enabled; }
    void setInfiniteAmmo(bool enabled) { infiniteAmmo_ = enabled; }
    bool infiniteHealth() const { return infiniteHealth_; }
    bool infiniteAmmo() const { return infiniteAmmo_; }

    void tick(Simulation& simulation, const Command& command);

private:
    void restore(Simulation& simulation);
    void record(const char* field, double original, double modified);

    std::ostream& log_;
    bool infiniteHealth_{};
    bool infiniteAmmo_{};
};

} // namespace arena
