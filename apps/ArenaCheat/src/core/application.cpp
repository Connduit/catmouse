#include "application.hpp"

#include "diagnostics/session_log.hpp"
#include "esp/overlay.hpp"
#include "features/feature_manager.hpp"
#include "game/game.hpp"
#include "gui/menu.hpp"
#include "process/process_manager.hpp"

#include <raylib.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace Arena::Cheat
{

ApplicationWindow::ApplicationWindow()
{
    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(478, 620, "ArenaCheat");
    if (!IsWindowReady())
    {
        return;
    }

    SetTargetFPS(60);
    directory_ = GetApplicationDirectory();
    font_ = LoadFontEx((directory_ + "assets/AtkinsonHyperlegible-Regular.ttf").c_str(),
                       32, nullptr, 0);
    if (ownsFont())
    {
        SetTextureFilter(font_.texture, TEXTURE_FILTER_BILINEAR);
    }
}

ApplicationWindow::~ApplicationWindow()
{
    if (ready())
    {
        if (ownsFont())
        {
            UnloadFont(font_);
        }
        CloseWindow();
    }
}

std::filesystem::path ApplicationWindow::directory() const
{
    return std::filesystem::path(std::u8string(directory_.begin(), directory_.end()));
}

bool ApplicationWindow::ownsFont() const
{
    return font_.texture.id != 0 && font_.texture.id != GetFontDefault().texture.id;
}

int runApplication()
{
    const ApplicationWindow window;
    if (!window.ready())
    {
        std::cerr << "ArenaCheat could not initialize its window\n";
        return 1;
    }
    const auto directory = window.directory();
    SessionLog log(directory);
    Game game(directory);
    FeatureManager features(log);
    Menu menu(window.font(), game, features);
    EspOverlay esp;

    TargetProcess process;
    auto observationStatus = ObservationStatus::NOT_ATTACHED;
    double nextScan = 0.0;
    while (!WindowShouldClose())
    {
        const double now = GetTime();
        if (now >= nextScan)
        {
            process = game.scan();
            observationStatus = game.observe(process);
            log.observe(process.status, process.pid, observationStatus);
            nextScan = now + 0.5;
        }

        const auto freshness = game.freshnessAt();
        const bool canWrite = game.canWrite();
        if (game.canWrite())
        {
            features.update(game);
        }
        menu.update(canWrite);
        esp.update(process, game.state(), game.espEnabled(), game.snaplinesEnabled());
        BeginDrawing();
        menu.draw(process, observationStatus, freshness, canWrite);
        EndDrawing();
    }
    return 0;
}

} // namespace Arena::Cheat
