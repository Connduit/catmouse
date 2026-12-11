#pragma once

#include "arena_game_state.hpp"

namespace Arena
{

using PlayerSnapshot = PlayerState;
using WeaponSnapshot = WeaponState;
using SnapshotMetadata = ObservationMetadata;
using ArenaGameSnapshot = ArenaGameState;

enum class SnapshotStatus
{
    NOT_ATTACHED,
    ANCHOR_MISSING,
    SIMULATION_UNBOUND,
    READ_FAILED,
    OK,
};

struct SnapshotResult
{
    SnapshotStatus status{SnapshotStatus::NOT_ATTACHED};
    std::optional<ArenaGameSnapshot> snapshot;
};

} // namespace Arena
