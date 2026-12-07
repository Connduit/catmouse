#pragma once

#include "bot_statistics.hpp"
#include "player_snapshot.hpp"
#include "snapshot_metadata.hpp"
#include "weapon_snapshot.hpp"

namespace arena {

struct ArenaLabSnapshot {
    PlayerSnapshot player;
    WeaponSnapshot weapon;
    BotStatistics bots;
    SnapshotMetadata metadata;
};

} // namespace arena
