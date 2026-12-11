#include "entity.hpp"

namespace Arena
{

void Vitality::damage(int amount)
{
    if (alive())
    {
        health = std::max(0, health - amount);
        if (!alive())
        {
            respawnTime = 3.0f;
        }
    }
}

bool Vitality::readyToRespawn(float dt)
{
    if (alive())
    {
        return false;
    }
    respawnTime -= dt;
    return respawnTime <= 0;
}

void Bot::update(float dt)
{
    if (life.readyToRespawn(dt))
    {
        *this = Bot{home, patrolDistance};
    }
    if (life.alive())
    {
        phase = std::fmod(phase + dt, 6.2831853f);
        position = home + Vec3{std::sin(phase) * patrolDistance, 0, 0};
        cooldown = std::max(0.0f, cooldown - dt);
    }
}

} // namespace Arena
