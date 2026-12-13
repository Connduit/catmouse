#include "speed.hpp"

#include "game/game.hpp"

#include <cmath>

namespace Arena::Cheat
{

void applySpeed(const Game& reader)
{
    const auto& state = reader.state();
    if (!state)
    {
        return;
    }

    const float speedMultiplier = reader.speedMultiplier();
    const float horizontalSpeed = 
        std::sqrt(state->player.velocity.x * state->player.velocity.x + 
                  state->player.velocity.z * state->player.velocity.z);
    if (horizontalSpeed <= 0.001f)
    {
        return;
    }

    const Vec3 velocity{
        state->player.velocity.x * speedMultiplier,
        state->player.velocity.y,
        state->player.velocity.z * speedMultiplier,
    };
    reader.writePlayerVelocity(velocity);
}
    
} // namespace Arena::Cheat
