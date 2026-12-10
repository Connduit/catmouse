#include "game.hpp"

#include <utility>

namespace Arena::Cheat
{

void Game::update(std::optional<ArenaLabSnapshot> snapshot)
{
    snapshot_ = std::move(snapshot);
}

OBSERVATION_FRESHNESS Game::freshnessAt(SnapshotMetadata::Clock::time_point now) const
{
    return snapshot_ ? snapshot_->metadata.freshnessAt(now) : OBSERVATION_FRESHNESS::UNAVAILABLE;
}

} // namespace Arena::Cheat
