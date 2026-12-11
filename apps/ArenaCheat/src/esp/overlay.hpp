#pragma once

#include "game/arena_game_state.hpp"

namespace Arena::Cheat
{
struct TargetProcess;

class EspOverlay
{
public:
    // Placeholder. No rendering or game-state access.
    void update(const TargetProcess&, const std::optional<ArenaGameState>&, bool, bool) const noexcept
    {
    }
};
}
