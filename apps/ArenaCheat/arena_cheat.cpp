#include "arena_lab_monitor.hpp"

#include <raylib.h>

#include <fstream>
#include <iostream>
#include <string>

namespace {

constexpr Color background{17, 23, 32, 255};
constexpr Color panel{29, 38, 51, 255};
constexpr Color outline{58, 72, 90, 255};
constexpr Color text{234, 242, 248, 255};
constexpr Color muted{162, 180, 196, 255};
constexpr Color accent{125, 225, 189, 255};

void label(Font font, const char* value, float x, float y, float size, Color color = text) {
    DrawTextEx(font, value, {x, y}, size, 0.5f, color);
}

void unavailableScenario(Font font, const char* title, float y) {
    DrawRectangleRounded({25, y, 428, 70}, 0.14f, 8, panel);
    label(font, title, 40, y + 8, 23);
    label(font, "Live state changes unavailable", 40, y + 37, 17, muted);
    label(font, "N/A", 381, y + 24, 18, muted);
}

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(478, 320, "ArenaCheat");
    if (!IsWindowReady()) {
        return 1;
    }
    SetTargetFPS(60);
    const std::string directory = GetApplicationDirectory();
    const std::string fontPath = directory + "assets/AtkinsonHyperlegible-Regular.ttf";
    const Font font = LoadFontEx(fontPath.c_str(), 32, nullptr, 0);
    if (font.texture.id != GetFontDefault().texture.id) {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }

    const std::filesystem::path applicationDirectory(std::u8string(directory.begin(), directory.end()));
    std::ofstream logFile(applicationDirectory / "ArenaCheat.log", std::ios::app);
    std::ostream& log = logFile ? logFile : std::clog;
    arena::ArenaLabMonitor monitor(applicationDirectory, log);
    arena::TargetObservation target;
    double nextScan = 0;
    while (!WindowShouldClose()) {
        const double now = GetTime();
        if (now >= nextScan) {
            target = monitor.refresh();
            nextScan = now + 0.5;
        }

        const bool detected = target.status == arena::TargetStatus::detected;
        const char* status = "ArenaLab not detected";
        if (target.status == arena::TargetStatus::scanUnavailable) {
            status = "ArenaLab detection unavailable";
        } else if (detected) {
            status = TextFormat("ArenaLab running (PID %u)", target.pid);
        }

        BeginDrawing();
        ClearBackground(background);
        label(font, "ArenaCheat", 24, 21, 34);
        label(font, "Live game monitor", 25, 60, 19, muted);
        label(font, status, 25, 98, 20, detected ? accent : muted);
        label(font, logFile ? "Read-only process detection" : "Read-only process detection / log unavailable",
              25, 124, 16, muted);
        DrawLine(25, 151, 453, 151, outline);

        unavailableScenario(font, "Infinite health", 162);
        unavailableScenario(font, "Infinite ammunition", 240);
        EndDrawing();
    }
    UnloadFont(font);
    CloseWindow();
}
