#include "aimbot.hpp"

#include "core/memory/Memory.hpp"
#include "diagnostics/session_log.hpp"
#include <Windows.h>

namespace arena::cheat {

void Aimbot::setEnabled(bool enabled, SessionLog& log) {
    if (enabled_ != enabled) {
        enabled_ = enabled;
        log.featureChanged("aimbot", enabled);
    }
}

void Aimbot::apply(Memory& reader) const {
    if (!enabled_ || !GetAsyncKeyState('V')) {
        return;
    }
    // TODO: getNearestPlayer
    // TODO: calculateAngle
    reader.writeYawPitchRoll(0.0f, 0.0f, 0.0f);
}

} // namespace arena::cheat
