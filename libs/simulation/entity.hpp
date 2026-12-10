#pragma once

#include "math.hpp"

namespace Arena
{

struct Vitality
{
    int health{100};
    float respawnTime{};

    bool alive() const
    {
        return health > 0;
    }
    void damage(int amount);
    bool readyToRespawn(float dt);
};

struct Bot
{
    Vec3 home;
    float patrolDistance{};
    Vec3 position{home};
    Vitality life;
    float phase{};
    float cooldown{};

    Box bounds() const
    {
        return bodyBox(position, 0.42f, 1.65f);
    }
    void update(float dt);
};

} // namespace Arena
