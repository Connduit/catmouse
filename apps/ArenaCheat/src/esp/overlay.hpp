#pragma once

namespace Arena::Cheat
{
struct ArenaGameState;
struct TargetProcess;

class EspOverlay
{
public:
    // Placeholder. No rendering or game-state access.
    void update(const TargetProcess&, const ArenaGameState&, bool, bool) const noexcept
    {
    }
};
}
