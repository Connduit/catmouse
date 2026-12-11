#include "aim_telemetry.hpp"
#include "input.hpp"
#include "introspect.hpp"
#include "render.hpp"
#include "simulation.hpp"

#include <algorithm>
#include <string>
#include <string_view>

#include <process.h>

namespace
{
// Live-state anchor published for external readers (ArenaCheat). The anchor is
// a global so it lives in the ArenaGame image's data segment at a stable
// address while the game runs.
volatile Arena::ArenaGameStateAnchor g_activeArenaGameState{
    .versionField = Arena::arenaGameStateVersion,
};
} // namespace

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "ArenaGame");
    if (!IsWindowReady())
    {
        return 1;
    }
    SetWindowMinSize(400, 300);
    DisableCursor();
    SetTargetFPS(120);

    const std::string fontPath =
        std::string(GetApplicationDirectory()) + "assets/AtkinsonHyperlegible-Regular.ttf";
    const Font hudFont = LoadFontEx(fontPath.c_str(), 32, nullptr, 0);
    if (hudFont.texture.id != GetFontDefault().texture.id)
    {
        SetTextureFilter(hudFont.texture, TEXTURE_FILTER_BILINEAR);
    }

    Arena::InputBuffer input;
    Arena::Simulation simulation;
    const std::string directory = GetApplicationDirectory();
    const std::filesystem::path statusPath =
        std::filesystem::path(std::u8string(directory.begin(), directory.end())) / Arena::antiCheatStatusFile;
    const auto pid = _getpid();
    const auto telemetry = Arena::telemetryPath(statusPath.parent_path(), pid);
    const auto aimPath = Arena::aimTelemetryPath(statusPath.parent_path(), pid);
    std::deque<Arena::AimFrame> aimFrames;
    std::uint64_t frameSequence = 0;
    double nextAimPublication = 0;
    unsigned heartbeatLosses = 0;
    bool heartbeatSeen = false;
    double nextTelemetry = 0;
    auto antiCheatStatus = Arena::ANTI_CHEAT_STATUS::UNAVAILABLE;
    double nextStatusCheck = 0;

    // Publish the anchor so external tools can locate the live Simulation by
    // scanning this process's image. Cleared on shutdown so readers can tell a
    // clean exit from a missing process apart.
    for (std::size_t i = 0; i < sizeof(Arena::arenaGameStateMagic); ++i)
    {
        g_activeArenaGameState.tag[i] = Arena::arenaGameStateMagic[i];
    }
    g_activeArenaGameState.simulationAddress =
        reinterpret_cast<std::uintptr_t>(&simulation);

    double accumulator = 0;
    while (!WindowShouldClose())
    {
        const double now = GetTime();
        if (now >= nextStatusCheck)
        {
            nextStatusCheck = now + 1;
            const auto status = Arena::readAntiCheatStatus(statusPath);
            if (status != antiCheatStatus)
            {
                if (status == Arena::ANTI_CHEAT_STATUS::MONITORING)
                {
                    heartbeatSeen = true;
                    TraceLog(LOG_INFO, "ANTICHEAT: Monitoring heartbeat detected");
                }
                else if (antiCheatStatus == Arena::ANTI_CHEAT_STATUS::MONITORING)
                {
                    if (status == Arena::ANTI_CHEAT_STATUS::STOPPED)
                    {
                        TraceLog(LOG_INFO, "ANTICHEAT: Monitoring stopped");
                    }
                    else
                    {
                        ++heartbeatLosses;
                        TraceLog(LOG_WARNING, "ANTICHEAT: Monitoring heartbeat lost");
                    }
                }
                antiCheatStatus = status;
            }
        }
        const auto mouse = input.sample();
        const float frameTime = GetFrameTime();
        Arena::AimFrame aim;
        aim.sequence = ++frameSequence;
        aim.time = now;
        aim.frameTime = frameTime;
        aim.mouseX = mouse.x;
        aim.mouseY = mouse.y;
        aim.continuous = simulation.player().life.alive();
        accumulator += std::min(frameTime, 0.1f);
        while (accumulator >= Arena::Simulation::tickSeconds)
        {
            const auto events = simulation.tick(input.consume());
            aim.shots += events.shot;
            aim.hits += events.hit;
            aim.continuous &= !events.respawned;
            accumulator -= Arena::Simulation::tickSeconds;
        }
        aim.position = simulation.player().position;
        aim.eyeHeight = simulation.player().eye().y - aim.position.y;
        aim.yaw = simulation.player().yaw;
        aim.pitch = simulation.player().pitch;
        aim.roll = simulation.player().roll;
        aim.continuous &= simulation.player().life.alive();
        for (std::size_t i = 0; i < simulation.bots().size(); ++i)
        {
            const auto& bot = simulation.bots()[i];
            aim.enemies[i] = {(bot.bounds().min + bot.bounds().max) * 0.5f,
                              simulation.visibleFromPlayer(bot)};
        }
        if (Arena::validAimFrame(aim))
        {
            if (aimFrames.size() == Arena::aimHistoryLimit)
            {
                aimFrames.pop_front();
            }
            aimFrames.push_back(aim);
        }
        if (now >= nextAimPublication && !aimFrames.empty() && aimFrames.back().sequence == frameSequence)
        {
            nextAimPublication = now + 0.25;
            Arena::publishAimFrames(aimPath, aimFrames);
        }
        if (now >= nextTelemetry)
        {
            nextTelemetry = now + 0.25;
            const auto& ledger = simulation.gameplayLedger();
            const auto& weapon = simulation.weapon();
            Arena::publishTelemetry(telemetry, {
                                                   Arena::unixMilliseconds(),
                                                   simulation.player().life.health,
                                                   weapon.rounds,
                                                   weapon.reserve,
                                                   ledger.health,
                                                   ledger.rounds,
                                                   ledger.reserve,
                                                   Arena::Vitality{}.health,
                                                   Arena::Weapon::capacity,
                                                   Arena::Weapon{}.reserve,
                                                   heartbeatLosses,
                                                   heartbeatSeen,
                                               });
        }
        Arena::render(simulation, hudFont);
    }

    g_activeArenaGameState.simulationAddress = 0;

    std::error_code telemetryError;
    std::filesystem::remove(telemetry, telemetryError);
    std::filesystem::remove(aimPath, telemetryError);
    UnloadFont(hudFont);
    EnableCursor();
    CloseWindow();
}
