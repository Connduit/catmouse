#pragma once

#include "arena_world.hpp"

#include <raylib.h>

namespace Arena
{

struct RenderOptions
{
    bool showDebugGeometry{};
    bool paused{};
    bool telemetryEnabled{true};
    unsigned droppedSimulationTicks{};
    unsigned kills{};
    unsigned killTarget{};
    float remainingSeconds{};
};

void render(const ArenaWorld& world, Font hudFont, const RenderOptions& options);

} // namespace Arena
