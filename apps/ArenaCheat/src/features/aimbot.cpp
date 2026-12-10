#include "aimbot.hpp"

#include "game/game.hpp"
#include <Windows.h>

namespace Arena::Cheat
{
void applyAimbot(const Game& reader)
{
    if (!GetAsyncKeyState('V'))
    {
        return;
    }
    reader.writeYawPitchRoll(0.0f, 0.0f, 0.0f);
}

} // namespace Arena::Cheat
