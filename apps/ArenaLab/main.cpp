#include "gameplay_telemetry.hpp"
#include "input.hpp"
#include "introspect.hpp"
#include "render.hpp"
#include "simulation.hpp"

#include <algorithm>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace {
// Live-state anchor published for external readers (ArenaCheat). The anchor is
// a global so it lives in the ArenaLab image's data segment at a stable
// address while the game runs.
volatile arena::ArenaLabStateAnchor g_activeArenaLabState{
    .versionField = arena::arenaLabStateVersion,
};
} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "ArenaLab");
    if (!IsWindowReady()) {
        return 1;
    }
    SetWindowMinSize(400, 300);
    DisableCursor();
    SetTargetFPS(120);

    const std::string fontPath =
        std::string(GetApplicationDirectory()) + "assets/AtkinsonHyperlegible-Regular.ttf";
    const Font hudFont = LoadFontEx(fontPath.c_str(), 32, nullptr, 0);
    if (hudFont.texture.id != GetFontDefault().texture.id) {
        SetTextureFilter(hudFont.texture, TEXTURE_FILTER_BILINEAR);
    }

    arena::InputBuffer input;
    arena::Simulation simulation;
    const std::string directory = GetApplicationDirectory();
    const std::filesystem::path statusPath =
        std::filesystem::path(std::u8string(directory.begin(), directory.end())) / arena::antiCheatStatusFile;
#ifdef _WIN32
    const auto pid = _getpid();
#else
    const auto pid = getpid();
#endif
    const auto telemetry = arena::telemetryPath(statusPath.parent_path(), pid);
    unsigned heartbeatLosses = 0;
    bool heartbeatSeen = false;
    double nextTelemetry = 0;
    auto antiCheatStatus = arena::AntiCheatStatus::unavailable;
    double nextStatusCheck = 0;

    // Publish the anchor so external tools can locate the live Simulation by
    // scanning this process's image. Cleared on shutdown so readers can tell a
    // clean exit from a missing process apart.
    for (std::size_t i = 0; i < sizeof(arena::arenaLabStateMagic); ++i) {
        g_activeArenaLabState.tag[i] = arena::arenaLabStateMagic[i];
    }
    g_activeArenaLabState.simulationAddress =
        reinterpret_cast<std::uintptr_t>(&simulation);

    double accumulator = 0;
    while (!WindowShouldClose()) {
        const double now = GetTime();
        if (now >= nextStatusCheck) {
            nextStatusCheck = now + 1;
            const auto status = arena::readAntiCheatStatus(statusPath);
            if (status != antiCheatStatus) {
                if (status == arena::AntiCheatStatus::monitoring) {
                    heartbeatSeen = true;
                    TraceLog(LOG_INFO, "ANTICHEAT: Monitoring heartbeat detected");
                } else if (antiCheatStatus == arena::AntiCheatStatus::monitoring) {
                    if (status == arena::AntiCheatStatus::stopped) {
                        TraceLog(LOG_INFO, "ANTICHEAT: Monitoring stopped");
                    } else {
                        ++heartbeatLosses;
                        TraceLog(LOG_WARNING, "ANTICHEAT: Monitoring heartbeat lost");
                    }
                }
                antiCheatStatus = status;
            }
        }
        input.sample();
        accumulator += std::min(GetFrameTime(), 0.1f);
        while (accumulator >= arena::Simulation::tickSeconds) {
            simulation.tick(input.consume());
            accumulator -= arena::Simulation::tickSeconds;
        }
        if (now >= nextTelemetry) {
            nextTelemetry = now + 0.25;
            const auto& ledger = simulation.gameplayLedger();
            const auto& weapon = simulation.weapon();
            arena::publishTelemetry(telemetry, {
                arena::unixMilliseconds(), simulation.player().life.health,
                weapon.rounds, weapon.reserve, ledger.health, ledger.rounds, ledger.reserve,
                arena::Vitality{}.health, arena::Weapon::capacity, arena::Weapon{}.reserve,
                heartbeatLosses, heartbeatSeen,
            });
        }
        arena::render(simulation, hudFont);
    }

    g_activeArenaLabState.simulationAddress = 0;

    std::error_code telemetryError;
    std::filesystem::remove(telemetry, telemetryError);
    UnloadFont(hudFont);
    EnableCursor();
    CloseWindow();
}
