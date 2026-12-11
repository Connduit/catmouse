#pragma once

#include "math.hpp"

#include <chrono>
#include <cstdint>
#include <optional>

namespace Arena
{

struct PlayerSnapshot
{
    int health{};
    bool alive{};
    float respawnTime{};
    Vec3 position{};
    Vec3 velocity{};
    float yaw{}, pitch{}, roll{};
    float hitIndicator{};
};

struct WeaponSnapshot
{
    int rounds{};
    int reserve{};
    float cooldown{};
    float reloadTime{};
};

struct BotStatistics
{
    int alive{};
    int total{};
};

enum class OBSERVATION_FRESHNESS
{
    UNAVAILABLE,
    VALID,
    STALE
};

struct SnapshotMetadata
{
    using Clock = std::chrono::steady_clock;

    Clock::time_point observedAt{};
    std::uint64_t sequence{};

    OBSERVATION_FRESHNESS freshnessAt(Clock::time_point now) const
    {
        if (sequence == 0 || now < observedAt)
        {
            return OBSERVATION_FRESHNESS::UNAVAILABLE;
        }
        return now - observedAt >= std::chrono::seconds(1)
                   ? OBSERVATION_FRESHNESS::STALE
                   : OBSERVATION_FRESHNESS::VALID;
    }
};

struct ArenaGameSnapshot
{
    PlayerSnapshot player;
    WeaponSnapshot weapon;
    BotStatistics bots;
    SnapshotMetadata metadata;
};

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
