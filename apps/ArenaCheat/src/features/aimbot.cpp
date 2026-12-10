#include "aimbot.hpp"

#include "memory/memory.hpp"
#include <Windows.h>
#include <cmath>

namespace Arena::Cheat
{
namespace
{

Vec3 calculateAngle(Vec3 origin, Vec3 target)
{
    const Vec3 offset = target - origin;
    const float horizontalDistance = std::sqrt(offset.x * offset.x + offset.z * offset.z);
    return {std::atan2(offset.x, -offset.z), std::atan2(offset.y, horizontalDistance), 0.0f};
}

} // namespace

void applyAimbot(Memory& reader)
{
    if (!GetAsyncKeyState('V'))
    {
        return;
    }
    // TODO: getNearestPlayer
    reader.writeYawPitchRoll(0.0f, 0.0f, 0.0f);
}

} // namespace Arena::Cheat
