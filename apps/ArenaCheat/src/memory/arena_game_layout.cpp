#include "arena_game_layout.hpp"

namespace Arena::Cheat
{

const ArenaGameOffsets& arenaGameOffsets()
{
    static const ArenaGameOffsets offsets{
        offsetof(ArenaGameMemoryLayout, player),
        offsetof(ArenaGameMemoryLayout, weapon),
        offsetof(ArenaGameMemoryLayout, bots),
        offsetof(ArenaGameMemoryLayout, hitIndicator),
    };
    return offsets;
}

} // namespace Arena::Cheat
