#pragma once

#include "core/ProcessManager.hpp"
#include "core/memory/Memory.hpp"
#include "features/aimbot.hpp"
#include "features/infinite_ammo.hpp"
#include "features/infinite_health.hpp"

#include <raylib.h>

#include <cstdint>
#include <filesystem>
#include <string>

namespace arena::cheat {

class ApplicationWindow {
public:
    ApplicationWindow();

    ~ApplicationWindow();

    ApplicationWindow(const ApplicationWindow&) = delete;
    ApplicationWindow& operator=(const ApplicationWindow&) = delete;

    bool ready() const { return IsWindowReady(); }
    Font font() const { return font_; }
    std::filesystem::path directory() const;

private:
    bool ownsFont() const;

    std::string directory_;
    Font font_{};
};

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

    InfiniteHealth& infiniteHealth() { return infiniteHealth_; }
    InfiniteAmmo& infiniteAmmo() { return infiniteAmmo_; }
    Aimbot& aimbot() { return aimbot_; }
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

int runApplication();

} // namespace arena::cheat
