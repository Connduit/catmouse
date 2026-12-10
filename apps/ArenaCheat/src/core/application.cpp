#include "application.hpp"

#include "diagnostics/session_log.hpp"
#include "features/feature_manager.hpp"
#include "game/game.hpp"
#include "gui/menu.hpp"
#include "memory/memory.hpp"
#include "process/process_manager.hpp"

#include <raylib.h>

#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <utility>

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
    Game game;
    FeatureManager features(log);
    Menu menu(window.font(), game, features);

    TargetProcess process;
    auto readStatus = MemoryReadStatus::notAttached;
    double nextScan = 0.0;
    while (!WindowShouldClose())
    {
        const double now = GetTime();
        if (now >= nextScan)
        {
            process = processes.scan();
            MemoryReadResult result;
            if (process.status == TargetStatus::detected && memory.connect(process.pid, process.executable))
            {
                result = memory.refresh();
            }
            else if (process.status == TargetStatus::notRunning)
            {
                memory.detach();
            }

            readStatus = result.status;
            game.update(readStatus == MemoryReadStatus::ok ? std::move(result.snapshot) : std::nullopt);
            if (memory.writable() && game.freshnessAt() == ObservationFreshness::valid)
            {
                features.update(memory);
            }
            log.observe(process.status, process.pid, readStatus);
            nextScan = now + 0.5;
        }

        const auto freshness = game.freshnessAt();
        const bool canWrite = memory.writable() && freshness == ObservationFreshness::valid;
        menu.update(canWrite);
        BeginDrawing();
        menu.draw(process, readStatus, freshness, canWrite);
        EndDrawing();
    }
    return 0;
}

} // namespace arena::cheat
