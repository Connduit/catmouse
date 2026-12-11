#pragma once

#include "math.hpp"

#include <chrono>
#include <cstdint>
#include <optional>
#include <vector>

namespace Arena
{

struct PlayerState
{
    int health{};
    bool alive{};
    float respawnTime{};
    Vec3 position{};
    Vec3 velocity{};
    float yaw{}, pitch{}, roll{};
    float hitIndicator{};
};

struct WeaponState
{
    int rounds{};
    int reserve{};
    float cooldown{};
    float reloadTime{};
};

struct BotState
{
    bool alive{};
    Vec3 position{};
};

struct BotStatistics
{
    int alive{};
    int total{};
    // TODO: Populate only from an offline replay or synthetic preview.
    std::vector<BotState> states;
};

enum class OBSERVATION_FRESHNESS
{
    UNAVAILABLE,
    VALID,
    STALE
};

struct ObservationMetadata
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

// Local state reconstructed from a memory read. This is not ArenaGame's
// internal Simulation state. It is ArenaCheat's normalized observation of it.
struct ArenaGameState
{
    PlayerState player;
    WeaponState weapon;
    BotStatistics bots;
    ObservationMetadata metadata;
};

enum class ObservationStatus
{
    NOT_ATTACHED,
    STATE_NOT_FOUND,
    READ_FAILED,
    OK
};

struct ObservationResult
{
    ObservationStatus status{ObservationStatus::NOT_ATTACHED};
    std::optional<ArenaGameState> state;
};

} // namespace Arena
