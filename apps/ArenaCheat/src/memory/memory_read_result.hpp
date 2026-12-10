#pragma once

#include "game/arena_lab_snapshot.hpp"

#include <optional>

namespace arena
{

enum class MemoryReadStatus
{
    notAttached,
    anchorMissing,
    simulationUnbound,
    readFailed,
    ok,
};

struct MemoryReadResult
{
    MemoryReadStatus status{MemoryReadStatus::notAttached};
    std::optional<ArenaLabSnapshot> snapshot;
};

} // namespace arena
