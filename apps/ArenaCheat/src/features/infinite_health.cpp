#include "infinite_health.hpp"

#include "core/memory/Memory.hpp"
#include "diagnostics/session_log.hpp"
#include "entity.hpp"

namespace arena::cheat {

void InfiniteHealth::setEnabled(bool enabled, SessionLog& log) {
    if (enabled_ != enabled) {
        enabled_ = enabled;
        log.featureChanged("infinite-health", enabled);
    }
}

void InfiniteHealth::apply(Memory& reader) const {
    if (!enabled_) {
        return;
    }
    reader.writePlayerHealth(Vitality{}.health);
}

} // namespace arena::cheat
