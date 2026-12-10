#include "application.hpp"

#include "core/ProcessManager.hpp"
#include "core/game.hpp"
#include "core/memory/Memory.hpp"
#include "diagnostics/session_log.hpp"
#include "features/feature_manager.hpp"
#include "gui/menu.hpp"

#include <raylib.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace arena::cheat
{

ApplicationWindow::ApplicationWindow()
{
    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(478, 458, "ArenaCheat");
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
    const ProcessManager processes(directory);
    Memory memory;
    Game game(memory);
    FeatureManager features(log);
    Menu menu(window.font(), game, features);

    double nextScan = 0.0;
    while (!WindowShouldClose())
    {
        const double now = GetTime();
        if (now >= nextScan)
        {
            const auto process = processes.scan();
            game.refresh(process);
            if (game.canWrite())
            {
                features.update(memory);
            }
            log.observe(process.status, process.pid, game.observation().status);
            nextScan = now + 0.5;
        }

        menu.update();
        BeginDrawing();
        menu.draw();
        EndDrawing();
    }
    return 0;
}

} // namespace arena::cheat
