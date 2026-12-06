#include "anti_cheat_status.hpp"
#include "input.hpp"
#include "render.hpp"
#include "simulation.hpp"

#include <string>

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
    auto antiCheatStatus = arena::AntiCheatStatus::unavailable;
    double nextStatusCheck = 0;
    double accumulator = 0;
    while (!WindowShouldClose()) {
        const double now = GetTime();
        if (now >= nextStatusCheck) {
            nextStatusCheck = now + 1;
            const auto status = arena::readAntiCheatStatus(statusPath);
            if (status != antiCheatStatus) {
                if (status == arena::AntiCheatStatus::monitoring) {
                    TraceLog(LOG_INFO, "ANTICHEAT: Monitoring heartbeat detected");
                } else if (antiCheatStatus == arena::AntiCheatStatus::monitoring) {
                    if (status == arena::AntiCheatStatus::stopped) {
                        TraceLog(LOG_INFO, "ANTICHEAT: Monitoring stopped");
                    } else {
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
        arena::render(simulation, hudFont);
    }
    UnloadFont(hudFont);
    EnableCursor();
    CloseWindow();
}
