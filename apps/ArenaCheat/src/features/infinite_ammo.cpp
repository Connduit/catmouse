#include "infinite_ammo.hpp"

#include "core/memory/Memory.hpp"
#include "diagnostics/session_log.hpp"
#include "weapon.hpp"

namespace arena::cheat {

void InfiniteAmmo::setEnabled(bool enabled, SessionLog& log) {
    if (enabled_ != enabled) {
        enabled_ = enabled;
        log.featureChanged("infinite-ammo", enabled);
    }
}

void InfiniteAmmo::apply(Memory& reader) const {
    if (!enabled_) {
        return;
    }
    reader.writeWeaponRounds(Weapon::capacity);
    reader.writeWeaponReserve(Weapon{}.reserve);
    reader.writeWeaponReloadTime(0.0f);
}

} // namespace arena::cheat
