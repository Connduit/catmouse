#pragma once

#include "game/arena_lab_snapshot.hpp"

#include <optional>

namespace Arena
{

enum class MEMORY_READ_STATUS
{
    NOT_ATTACHED,
    ANCHOR_MISSING,
    SIMULATION_UNBOUND,
    READ_FAILED,
    OK,
};

struct MemoryReadResult
{
    MEMORY_READ_STATUS status{MEMORY_READ_STATUS::NOT_ATTACHED};
    std::optional<ArenaLabSnapshot> snapshot;
};

} // namespace Arena
