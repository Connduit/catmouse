#include "live_game_session.hpp"

#include "diagnostics/session_log.hpp"
#include "entity.hpp"
#include "weapon.hpp"

#include <Windows.h>

namespace arena::cheat {

LiveGameSession::LiveGameSession(const std::filesystem::path& applicationDirectory, SessionLog& log)
    : target_(applicationDirectory), log_(log) {}

TargetObservation LiveGameSession::refresh() {
    const auto process = target_.scan();
    TargetObservation result{process.status, process.pid};
    if (process.status == TargetStatus::detected) {
        if (attachedPid_ != process.pid || attachedExecutable_ != process.executable) {
            reader_.detach();
            if (reader_.attach(process.pid, process.executable)) {
                attachedPid_ = process.pid;
                attachedExecutable_ = process.executable;
            } else {
                attachedPid_ = 0;
                attachedExecutable_.clear();
            }
        }
        if (reader_.attached()) {
            result.memory = reader_.refresh();
            if (result.memory.freshnessAt() == ObservationFreshness::valid) {
                if (infiniteHealth_) {
                    applyInfiniteHealth();
                }
                if (infiniteAmmo_) {
                    applyInfiniteAmmo();
                }
                if (aimbot_ && GetAsyncKeyState('V')) {
                    applyAimbot();
                }
            }
        }
    } else if (process.status == TargetStatus::notRunning && attachedPid_ != 0) {
        reader_.detach();
        attachedPid_ = 0;
        attachedExecutable_.clear();
    }
    log_.observe(result.status, result.pid, result.memory.status);
    return result;
}

void LiveGameSession::setInfiniteHealth(bool enabled) {
    if (infiniteHealth_ != enabled) {
        infiniteHealth_ = enabled;
        log_.featureChanged("infinite-health", enabled);
    }
}

void LiveGameSession::setInfiniteAmmo(bool enabled) {
    if (infiniteAmmo_ != enabled) {
        infiniteAmmo_ = enabled;
        log_.featureChanged("infinite-ammo", enabled);
    }
}

void LiveGameSession::setAimbot(bool enabled) {
    if (aimbot_ != enabled) {
        aimbot_ = enabled;
        log_.featureChanged("aimbot", enabled);
    }
}

bool LiveGameSession::writerAttached() const {
    return reader_.writable();
}

void LiveGameSession::applyInfiniteHealth() {
    reader_.writePlayerHealth(Vitality{}.health);
}

void LiveGameSession::applyInfiniteAmmo() {
    reader_.writeWeaponRounds(Weapon::capacity);
    reader_.writeWeaponReserve(Weapon{}.reserve);
    reader_.writeWeaponReloadTime(0.0f);
}

void LiveGameSession::applyAimbot() {
    // TODO: getNearestPlayer
    // TODO: calculateAngle
    reader_.writeYawPitchRoll(0.0f, 0.0f, 0.0f);
}

} // namespace arena::cheat
