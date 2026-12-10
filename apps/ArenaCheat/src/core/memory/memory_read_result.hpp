#pragma once

#include "core/arena_lab_snapshot.hpp"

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

    ObservationFreshness freshnessAt(
        SnapshotMetadata::Clock::time_point now = SnapshotMetadata::Clock::now()) const
    {
        return status == MemoryReadStatus::ok && snapshot
                   ? snapshot->metadata.freshnessAt(now)
                   : ObservationFreshness::unavailable;
    }
};

} // namespace arena
