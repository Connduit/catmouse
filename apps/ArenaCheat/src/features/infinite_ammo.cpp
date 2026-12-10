#include "infinite_ammo.hpp"

#include "core/memory/Memory.hpp"
#include "weapon.hpp"

namespace arena::cheat
{

void applyInfiniteAmmo(Memory& reader)
{
    reader.writeWeaponRounds(Weapon::capacity);
    reader.writeWeaponReserve(Weapon{}.reserve);
    reader.writeWeaponReloadTime(0.0f);
}

} // namespace arena::cheat
