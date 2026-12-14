#include "aim_telemetry.hpp"
#include "config.hpp"
#include "input.hpp"
#include "introspect.hpp"
#include "match.hpp"
#include "menu.hpp"
#include "render.hpp"
#include "arena_world.hpp"

#include <algorithm>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <memory>
#include <string>

#include <process.h>

namespace
{
// Live-state anchor published for external readers (ArenaCheat). The anchor is
// a global so it lives in the ArenaGame image's data segment at a stable
// address while the game runs.
volatile Arena::ArenaGameStateAnchor g_activeArenaGameState{
    .versionField = Arena::arenaGameStateVersion,
};
std::unique_ptr<Arena::ArenaWorld> g_world;
} // namespace

int main()
{
    enum class Screen
    {
        MainMenu,
        Settings,
        PauseMenu,
        Results,
        Game
    };

    const std::string applicationDirectoryString = GetApplicationDirectory();
    const std::filesystem::path applicationDirectory(applicationDirectoryString);
    Arena::ArenaConfig config = Arena::ArenaConfig::load(applicationDirectory / "ArenaGame.cfg");

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "ArenaGame");
    if (!IsWindowReady())
    {
        return 1;
    }
    SetExitKey(KEY_NULL);
    SetWindowMinSize(600, 600);
    DisableCursor();
    SetTargetFPS(120);

    const std::string fontPath = (applicationDirectory / "assets" /
                                  "AtkinsonHyperlegible-Regular.ttf").string();
    Font hudFont = LoadFontEx(fontPath.c_str(), 32, nullptr, 0);
    const bool customFontLoaded = hudFont.texture.id != 0;
    if (!customFontLoaded)
    {
        hudFont = GetFontDefault();
        TraceLog(LOG_WARNING, "ARENA: HUD font not found, using raylib default");
    }
    if (customFontLoaded)
    {
        SetTextureFilter(hudFont.texture, TEXTURE_FILTER_BILINEAR);
    }

    Arena::InputBuffer input;
    g_world = std::make_unique<Arena::ArenaWorld>();
    Arena::Match match;
    const std::filesystem::path statusPath = applicationDirectory / Arena::antiCheatStatusFile;
    const auto pid = _getpid();
    const auto telemetry = Arena::telemetryPath(statusPath.parent_path(), pid);
    const auto aimPath = Arena::aimTelemetryPath(statusPath.parent_path(), pid);
    std::error_code telemetryError;
    std::filesystem::remove(telemetry, telemetryError);
    std::filesystem::remove(aimPath, telemetryError);
    std::deque<Arena::AimFrame> aimFrames;
    std::uint64_t frameSequence = 0;
    double nextAimPublication = 0;
    unsigned heartbeatLosses = 0;
    bool heartbeatSeen = false;
    double nextTelemetry = 0;
    auto antiCheatStatus = Arena::ANTI_CHEAT_STATUS::UNAVAILABLE;
    double nextStatusCheck = 0;

    // Publish the anchor so external tools can locate the live ArenaWorld by
    // scanning this process's image. Cleared on shutdown so readers can tell a
    // clean exit from a missing process apart.
    for (std::size_t i = 0; i < sizeof(Arena::arenaGameStateMagic); ++i)
    {
        g_activeArenaGameState.tag[i] = Arena::arenaGameStateMagic[i];
    }
    g_activeArenaGameState.worldAddress =
        reinterpret_cast<std::uintptr_t>(g_world.get());

    double accumulator = 0;
    bool paused = config.startPaused;
    bool showDebugGeometry = false;
    unsigned droppedSimulationTicks = 0;
    Screen screen = Screen::MainMenu;
    Screen settingsReturnScreen = Screen::MainMenu;
    while (!WindowShouldClose())
    {
        if (screen != Screen::Game)
        {
            EnableCursor();
            input.clear();
            Arena::MenuAction action = Arena::MenuAction::None;
            if (screen == Screen::MainMenu)
            {
                action = Arena::updateMainMenu();
                BeginDrawing();
                Arena::drawMainMenu(hudFont);
                EndDrawing();
            }
            else if (screen == Screen::PauseMenu)
            {
                action = Arena::updatePauseMenu();
                BeginDrawing();
                Arena::drawPauseMenu(hudFont);
                EndDrawing();
            }
            else if (screen == Screen::Results)
            {
                action = Arena::updateResults();
                BeginDrawing();
                Arena::drawResults(hudFont, match.outcome(), match.kills());
                EndDrawing();
            }
            else
            {
                action = Arena::updateSettings(config);
                BeginDrawing();
                Arena::drawSettings(hudFont, config);
                EndDrawing();
            }

            if (action == Arena::MenuAction::StartGame)
            {
                g_world->reset();
                match.reset();
                accumulator = 0;
                aimFrames.clear();
                paused = config.startPaused;
                screen = Screen::Game;
            }
            else if (action == Arena::MenuAction::ResumeGame)
            {
                paused = false;
                screen = Screen::Game;
            }
            else if (action == Arena::MenuAction::RestartGame)
            {
                g_world->reset();
                match.reset();
                accumulator = 0;
                aimFrames.clear();
                paused = config.startPaused;
                screen = Screen::Game;
            }
            else if (action == Arena::MenuAction::OpenSettings)
            {
                settingsReturnScreen = screen;
                screen = Screen::Settings;
            }
            else if (action == Arena::MenuAction::Back)
            {
                config.save(applicationDirectory / "ArenaGame.cfg");
                screen = settingsReturnScreen;
            }
            else if (action == Arena::MenuAction::MainMenu)
            {
                paused = false;
                config.save(applicationDirectory / "ArenaGame.cfg");
                screen = Screen::MainMenu;
            }
            else if (action == Arena::MenuAction::Quit)
            {
                break;
            }
            continue;
        }

        DisableCursor();
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_F10))
        {
            input.clear();
            EnableCursor();
            paused = true;
            screen = Screen::PauseMenu;
            continue;
        }
        if (IsKeyPressed(KEY_F5))
        {
            g_world->reset();
            match.reset();
            accumulator = 0;
            aimFrames.clear();
        }
        if (IsKeyPressed(KEY_F3))
        {
            showDebugGeometry = !showDebugGeometry;
        }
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
        const bool inputEnabled = !paused && IsWindowFocused();
        const auto mouse = input.sample(config.mouseSensitivity, config.invertMouseY, inputEnabled);
        const float frameTime = GetFrameTime();
        Arena::AimFrame aim;
        aim.sequence = ++frameSequence;
        aim.time = now;
        aim.frameTime = frameTime;
        aim.mouseX = mouse.x;
        aim.mouseY = mouse.y;
        aim.continuous = g_world->player().life.alive();
        if (!paused)
        {
            accumulator += std::min(frameTime, 0.1f);
            int ticks = 0;
            while (accumulator >= Arena::ArenaWorld::tickSeconds &&
                   ticks < config.maxSimulationTicksPerFrame)
            {
                const auto events = g_world->tick(input.consume());
                aim.shots += events.shot;
                aim.hits += events.hit;
                aim.continuous &= !events.respawned;
                if (events.botDefeated)
                {
                    match.recordKill();
                }
                match.advance(static_cast<float>(Arena::ArenaWorld::tickSeconds));
                accumulator -= Arena::ArenaWorld::tickSeconds;
                ++ticks;
            }
            if (accumulator >= Arena::ArenaWorld::tickSeconds)
            {
                accumulator = 0;
                ++droppedSimulationTicks;
            }
        }
        aim.position = g_world->player().position;
        aim.eyeHeight = g_world->player().eye().y - aim.position.y;
        aim.yaw = g_world->player().yaw;
        aim.pitch = g_world->player().pitch;
        aim.roll = g_world->player().roll;
        aim.continuous &= g_world->player().life.alive();
        for (std::size_t i = 0; i < g_world->bots().size(); ++i)
        {
            const auto& bot = g_world->bots()[i];
            aim.enemies[i] = {(bot.bounds().min + bot.bounds().max) * 0.5f,
                              g_world->visibleFromPlayer(bot)};
        }
        if (Arena::validAimFrame(aim))
        {
            if (aimFrames.size() == Arena::aimHistoryLimit)
            {
                aimFrames.pop_front();
            }
            aimFrames.push_back(aim);
        }
        if (config.telemetryEnabled && now >= nextAimPublication && !aimFrames.empty() &&
            aimFrames.back().sequence == frameSequence)
        {
            nextAimPublication = now + 0.25;
            Arena::publishAimFrames(aimPath, aimFrames);
        }
        if (config.telemetryEnabled && now >= nextTelemetry)
        {
            nextTelemetry = now + 0.25;
            const auto& ledger = g_world->gameplayLedger();
            const auto& weapon = g_world->weapon();
            Arena::publishTelemetry(telemetry, {
                                                   Arena::unixMilliseconds(),
                                                   g_world->player().life.health,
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
        if (match.finished())
        {
            input.clear();
            EnableCursor();
            screen = Screen::Results;
            continue;
        }
        Arena::render(*g_world, hudFont,
                      {.showDebugGeometry = showDebugGeometry,
                       .paused = paused,
                       .telemetryEnabled = config.telemetryEnabled,
                       .droppedSimulationTicks = droppedSimulationTicks,
                       .kills = match.kills(),
                       .killTarget = Arena::Match::killTarget,
                       .remainingSeconds = match.remainingSeconds()});
    }

    g_activeArenaGameState.worldAddress = 0;
    g_world.reset();

    std::filesystem::remove(telemetry, telemetryError);
    std::filesystem::remove(aimPath, telemetryError);
    if (customFontLoaded)
    {
        UnloadFont(hudFont);
    }
    EnableCursor();
    CloseWindow();
    return 0;
}
