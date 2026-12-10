#include "aimbot.hpp"

#include "memory/memory.hpp"
#include <Windows.h>

namespace Arena::Cheat
{

void applyAimbot(Memory& reader)
{
    if (!GetAsyncKeyState('V'))
    {
        return;
    }
    // TODO: getNearestPlayer
    // TODO: calculateAngle
    reader.writeYawPitchRoll(0.0f, 0.0f, 0.0f);
}

} // namespace Arena::Cheat
