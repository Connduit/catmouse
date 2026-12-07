#pragma once

#include "backend/memory/arena_lab_memory_reader.hpp"
#include "target/arena_lab_target.hpp"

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
    bool infiniteHealth() const { return infiniteHealth_; }
    void setInfiniteAmmo(bool enabled);
    bool infiniteAmmo() const { return infiniteAmmo_; }
    void setAimbot(bool enabled);
    bool aimbot() const { return aimbot_; }
    bool writerAttached() const;

private:
    void applyInfiniteHealth();
    void applyInfiniteAmmo();
    void applyAimbot();

    ArenaLabTarget target_;
    SessionLog& log_;
    ArenaLabMemoryReader reader_;
    std::uint32_t attachedPid_{};
    std::filesystem::path attachedExecutable_;
    bool infiniteHealth_{};
    bool infiniteAmmo_{};
    bool aimbot_{};
};

} // namespace arena::cheat
