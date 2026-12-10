#include "infinite_ammo.hpp"

#include "game/game.hpp"

namespace Arena::Cheat
{

void applyInfiniteAmmo(const Game& reader)
{
    reader.writeWeaponRounds(Game::magazineCapacity());
    reader.writeWeaponReserve(Game::defaultReserve());
    reader.writeWeaponReloadTime(0.0f);
}

} // namespace Arena::Cheat
