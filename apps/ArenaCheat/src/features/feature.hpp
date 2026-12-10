#pragma once

namespace Arena
{
class Memory;
}

namespace Arena::Cheat
{

enum class FEATURE_ID
{
    INFINITE_HEALTH,
    INFINITE_AMMO,
    AIMBOT,
    COUNT
};

struct Feature
{
    const char* name;
    void (*apply)(Memory&);
    bool enabled{};
};

} // namespace Arena::Cheat
