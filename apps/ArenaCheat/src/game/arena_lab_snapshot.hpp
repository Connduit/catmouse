#pragma once

#include "math.hpp"

#include <chrono>
#include <cstdint>

namespace arena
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

enum class ObservationFreshness
{
    unavailable,
    valid,
    stale
};

struct SnapshotMetadata
{
    using Clock = std::chrono::steady_clock;

    Clock::time_point observedAt{};
    std::uint64_t sequence{};

    ObservationFreshness freshnessAt(Clock::time_point now) const
    {
        if (sequence == 0 || now < observedAt)
        {
            return ObservationFreshness::unavailable;
        }
        return now - observedAt >= std::chrono::seconds(1)
                   ? ObservationFreshness::stale
                   : ObservationFreshness::valid;
    }
};

struct ArenaLabSnapshot
{
    PlayerSnapshot player;
    WeaponSnapshot weapon;
    BotStatistics bots;
    SnapshotMetadata metadata;
};

} // namespace arena
