#pragma once

#include <array>
#include <cstddef>

namespace Arena::Cheat
{

// Reconstructed ArenaGame memory types. These intentionally do not include the 
// ArenaGame simulation headers: the reader owns its copy of the target layout.
struct ArenaGameVec3Memory
{
    float x{}, y{}, z{};
};

struct ArenaGameVitalityMemory
{
    int health{100};
    float respawnTime{};
};

struct ArenaGamePlayerMemory
{
    ArenaGameVec3Memory position{};
    ArenaGameVec3Memory velocity{};
    float yaw{}, pitch{}, roll{};
    bool grounded{};
    ArenaGameVitalityMemory life{};
};

struct ArenaGameWeaponMemory
{
    int rounds{12};
    int reserve{60};
    float cooldown{}, reloadTime{};
};

struct ArenaGameBotMemory
{
    ArenaGameVec3Memory home{};
    float patrolDistance{};
    ArenaGameVec3Memory position{};
    ArenaGameVitalityMemory life{};
    float phase{}, cooldown{};
};

struct ArenaGameBoxMemory
{
    ArenaGameVec3Memory min{}, max{};
};

struct ArenaGameGameplayLedgerMemory
{
    int health{};
    int rounds{};
    int reserve{};
};

struct ArenaGameMemoryLayout
{
    ArenaGamePlayerMemory player{};
    ArenaGameWeaponMemory weapon{};
    std::array<ArenaGameBotMemory, 4> bots{};
    std::array<ArenaGameBoxMemory, 10> solids{};
    float hitIndicator{};
    ArenaGameGameplayLedgerMemory gameplayLedger{};
};

struct ArenaGameOffsets
{
    std::size_t player;
    std::size_t weapon;
    std::size_t bots;
    std::size_t hitIndicator;
};

const ArenaGameOffsets& arenaGameOffsets();

} // namespace Arena::Cheat
