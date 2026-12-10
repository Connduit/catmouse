#include "aimbot.hpp"

#include "core/memory/Memory.hpp"
#include <Windows.h>

namespace arena::cheat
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

} // namespace arena::cheat
