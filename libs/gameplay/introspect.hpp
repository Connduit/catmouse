#pragma once

#include <cstdint>

namespace Arena
{

// Live-state anchor ArenaGame publishes in its own address space. ArenaCheat
// scans the ArenaGame executable module for the magic bytes, then reads the
// published pointer to the live ArenaWorld object.
//
// This header is intentionally dependency-free so it can be included by the
// game, the cheat, and tests without dragging in the full ArenaWorld type.
// Keep the layout plain (no virtuals, no padding surprises) so it can be read
// verbatim from foreign process memory.

constexpr char arenaGameStateMagic[16] = {
    'A', 'R', 'E', 'N', 'A', 'G', 'A', 'M',
    '_', 'S', 'T', 'A', 'T', 'E', '\0'};

constexpr std::uint32_t arenaGameStateVersion = 3;

struct ArenaGameStateAnchor
{
    char tag[16]{}; // arenaGameStateMagic at runtime
    std::uint32_t versionField{};
    std::uint32_t reserved{};
    std::uintptr_t worldAddress{}; // &world inside ArenaGame
};

} // namespace Arena
