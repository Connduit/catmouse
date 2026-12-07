#pragma once

#include <cstdint>

namespace arena {

// Live-state anchor ArenaLab publishes in its own address space. ArenaCheat
// scans the ArenaLab executable module for the magic bytes, then reads the
// published pointer to the live Simulation object.
//
// This header is intentionally dependency-free so it can be included by the
// game, the cheat, and tests without dragging in the full Simulation type.
// Keep the layout plain (no virtuals, no padding surprises) so it can be read
// verbatim from foreign process memory.

constexpr char arenaLabStateMagic[16] = {
    'A', 'R', 'E', 'N', 'A', 'L', 'A', 'B',
    '_', 'S', 'T', 'A', 'T', 'E', '1', '\0'
};

constexpr std::uint32_t arenaLabStateVersion = 1;

struct ArenaLabStateAnchor {
    char tag[16]{};                              // arenaLabStateMagic at runtime
    std::uint32_t versionField{};
    std::uint32_t reserved{};
    std::uintptr_t simulationAddress{};          // &simulation inside ArenaLab
};

} // namespace arena
