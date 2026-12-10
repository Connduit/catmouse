#include "player.hpp"

#include <numbers>

namespace arena
{
namespace
{

bool overlaps(float low, float high, float otherLow, float otherHigh)
{
    return low < otherHigh && high > otherLow;
}

float clipMotion(const Box& body, float Vec3::* axis, float movement,
                 float Vec3::* first, float Vec3::* second, std::span<const Box> solids)
{
    for (const Box& solid : solids)
    {
        if (!overlaps(body.min.*first, body.max.*first, solid.min.*first, solid.max.*first) ||
            !overlaps(body.min.*second, body.max.*second, solid.min.*second, solid.max.*second))
        {
            continue;
        }
        if (movement > 0 && body.max.*axis <= solid.min.*axis + 0.00001f)
        {
            movement = std::min(movement, std::max(0.0f, solid.min.*axis - body.max.*axis));
        }
        if (movement < 0 && body.min.*axis >= solid.max.*axis - 0.00001f)
        {
            movement = std::max(movement, std::min(0.0f, solid.max.*axis - body.min.*axis));
        }
    }
    return movement;
}

} // namespace

Vec3 Player::aim() const
{
    return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
}

void Player::move(const Command& command, float dt, std::span<const Box> solids)
{
    yaw = std::remainder(yaw + command.yawDelta, 2 * std::numbers::pi_v<float>);
    pitch = std::clamp(pitch + command.pitchDelta, -1.55f, 1.55f);
    const Vec3 forward{std::sin(yaw), 0, -std::cos(yaw)};
    const Vec3 right{std::cos(yaw), 0, std::sin(yaw)};
    const float magnitude = std::hypot(command.forward, command.strafe);
    const float speed = command.sprint ? 7.5f : 4.5f;
    const Vec3 horizontal = (forward * command.forward + right * command.strafe) *
                            (speed / std::max(1.0f, magnitude));

    if (command.jump && grounded)
    {
        velocity.y = 6.5f;
    }
    velocity.y = std::max(-30.0f, velocity.y - 19.0f * dt);
    const float dx = clipMotion(bounds(), &Vec3::x, horizontal.x * dt, &Vec3::y, &Vec3::z, solids);
    position.x += dx;
    const float dz = clipMotion(bounds(), &Vec3::z, horizontal.z * dt, &Vec3::x, &Vec3::y, solids);
    position.z += dz;
    const float dy = clipMotion(bounds(), &Vec3::y, velocity.y * dt, &Vec3::x, &Vec3::z, solids);
    position.y += dy;
    grounded = velocity.y < 0 && dy != velocity.y * dt;
    velocity = {dx / dt, dy == velocity.y * dt ? velocity.y : 0.0f, dz / dt};
}

} // namespace arena
