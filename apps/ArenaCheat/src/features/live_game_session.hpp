#pragma once

#include "aimbot.hpp"
#include "core/ProcessManager.hpp"
#include "core/memory/Memory.hpp"
#include "infinite_ammo.hpp"
#include "infinite_health.hpp"

namespace arena::cheat {

class SessionLog;

struct TargetObservation {
    TargetStatus status{TargetStatus::notRunning};
    std::uint32_t pid{};
    MemoryReadResult memory{};
};

class LiveGameSession {
public:
    LiveGameSession(const std::filesystem::path& applicationDirectory, SessionLog& log);
    TargetObservation refresh();

    void setInfiniteHealth(bool enabled);
    bool infiniteHealth() const { return infiniteHealth_.enabled(); }
    void setInfiniteAmmo(bool enabled);
    bool infiniteAmmo() const { return infiniteAmmo_.enabled(); }
    void setAimbot(bool enabled);
    bool aimbot() const { return aimbot_.enabled(); }
    bool writerAttached() const;

private:
    ProcessManager target_;
    SessionLog& log_;
    Memory reader_;
    std::uint32_t attachedPid_{};
    std::filesystem::path attachedExecutable_;
    InfiniteHealth infiniteHealth_;
    InfiniteAmmo infiniteAmmo_;
    Aimbot aimbot_;
};

} // namespace arena::cheat
