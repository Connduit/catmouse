#pragma once

#include "math.hpp"

namespace arena
{

struct PlayerSnapshot
{
    int health{};
    bool alive{};
    float respawnTime{};
    Vec3 position{};
    Vec3 velocity{};
    float yaw{}, pitch{}, roll{};
    float hitIndicator{};
};

} // namespace arena
