#include "infinite_health.hpp"

#include "game/game.hpp"

namespace Arena::Cheat
{

void applyInfiniteHealth(const Game& reader)
{
    reader.writePlayerHealth(Game::maximumHealth());
}

} // namespace Arena::Cheat
