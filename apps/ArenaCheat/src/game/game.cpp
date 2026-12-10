#include "game.hpp"

#include <utility>

namespace arena::cheat
{

void Game::update(std::optional<ArenaLabSnapshot> snapshot)
{
    snapshot_ = std::move(snapshot);
}

ObservationFreshness Game::freshnessAt(SnapshotMetadata::Clock::time_point now) const
{
    return snapshot_ ? snapshot_->metadata.freshnessAt(now) : ObservationFreshness::unavailable;
}

} // namespace arena::cheat
