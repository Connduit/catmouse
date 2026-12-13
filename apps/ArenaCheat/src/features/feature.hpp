#pragma once

namespace Arena::Cheat
{

class Game;

enum class FEATURE_ID
{
    INFINITE_HEALTH,
    INFINITE_AMMO,
    AIMBOT,
    SPEED,
    COUNT
};

struct Feature
{
    const char* name;
    void (*apply)(const Game&);
    bool enabled{};
};

} // namespace Arena::Cheat
