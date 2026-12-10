#include "infinite_ammo.hpp"

#include "memory/memory.hpp"
#include "weapon.hpp"

namespace Arena::Cheat
{

void applyInfiniteAmmo(Memory& reader)
{
    reader.writeWeaponRounds(Weapon::capacity);
    reader.writeWeaponReserve(Weapon{}.reserve);
    reader.writeWeaponReloadTime(0.0f);
}

} // namespace Arena::Cheat
