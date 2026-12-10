#pragma once

#include "entity.hpp"

#include <span>

namespace arena
{

struct Command
{
    float forward{}, strafe{};
    float yawDelta{}, pitchDelta{};
    bool sprint{}, jump{}, fire{}, reload{};
};

struct Player
{
    Vec3 position{0, 0, 10};
    Vec3 velocity;
    float yaw{}, pitch{}, roll{};
    bool grounded{};
    Vitality life;

    Vec3 eye() const
    {
        return position + Vec3{0, 1.55f, 0};
    }
    Box bounds() const
    {
        return bodyBox(position, 0.33f, 1.75f);
    }
    Vec3 aim() const;
    void move(const Command& command, float dt, std::span<const Box> solids);
};

} // namespace arena
