#include "aimbot.hpp"

#include "game/game.hpp"
#include "math.hpp"

#include <Windows.h>
#include <cmath>
#include <limits>

namespace Arena::Cheat
{

namespace
{

const BotState* nearestAliveBot(const ArenaGameState& state)
{
    const BotState* nearest = nullptr;
    float nearestDistanceSquared = std::numeric_limits<float>::max();
    for (const auto& bot : state.bots.states)
    {
        if (!bot.alive)
        {
            continue;
        }

        const Vec3 offset = bot.position - state.player.position;
        const float distanceSquared = 
            offset.x * offset.x + offset.y * offset.y + offset.z * offset.z;
        if (distanceSquared < nearestDistanceSquared)
        {
            nearest = &bot;
            nearestDistanceSquared = distanceSquared;
        }
    }
    return nearest;
}

Vec3 calculateAngle(Vec3 origin, Vec3 target)
{
    const Vec3 offset = target - origin;
    const float horizontalDistance = std::sqrt(offset.x * offset.x + offset.z * offset.z);
    return {std::atan2(offset.x, -offset.z), std::atan2(offset.y, horizontalDistance), 0.0f};
}

} // namespace

void applyAimbot(const Game& reader)
{
    if (!GetAsyncKeyState('V'))
    {
        return;
    }

    const auto& state = reader.state();
    if (!state)
    {
        return;
    }

    const BotState* target = nearestAliveBot(*state);
    if (!target)
    {
        return;
    }

    const Vec3 angle = calculateAngle(state->player.position, target->position);
    reader.writeYawPitchRoll(angle.x, angle.y, angle.z);
}

} // namespace Arena::Cheat
