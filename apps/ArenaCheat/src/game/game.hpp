#pragma once

#include "arena_lab_snapshot.hpp"

#include <optional>

namespace Arena::Cheat
{

class Game
{
public:
    void update(std::optional<ArenaLabSnapshot> snapshot);

    const std::optional<ArenaLabSnapshot>& snapshot() const
    {
        return snapshot_;
    }

    OBSERVATION_FRESHNESS freshnessAt(
        SnapshotMetadata::Clock::time_point now = SnapshotMetadata::Clock::now()) const;

private:
    std::optional<ArenaLabSnapshot> snapshot_;
};

} // namespace Arena::Cheat
