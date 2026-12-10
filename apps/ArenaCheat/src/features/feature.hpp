#pragma once

namespace arena
{
class Memory;
}

namespace arena::cheat
{

enum class FeatureId
{
    infiniteHealth,
    infiniteAmmo,
    aimbot,
    count
};

struct Feature
{
    const char* name;
    void (*apply)(Memory&);
    bool enabled{};
};

} // namespace arena::cheat
