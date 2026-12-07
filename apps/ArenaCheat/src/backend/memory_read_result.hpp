#pragma once

#include "math.hpp"

namespace arena {

enum class MemoryReadStatus {
    notAttached,
    anchorMissing,
    simulationUnbound,
    readFailed,
    ok,
};

struct ArenaLabSnapshot {
    int playerHealth{};
    bool playerAlive{};
    float playerRespawnTime{};
    Vec3 playerPosition{};
    Vec3 playerVelocity{};
    float playerYaw{};
    float playerPitch{};
    float playerRoll{};
    int weaponRounds{};
    int weaponReserve{};
    float weaponCooldown{};
    float weaponReloadTime{};
    int botsAlive{};
    int botsTotal{};
    float hitIndicator{};
};

struct MemoryReadResult {
    MemoryReadStatus status{MemoryReadStatus::notAttached};
    ArenaLabSnapshot snapshot{};
};

} // namespace arena
