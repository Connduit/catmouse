#include "input.hpp"
#include "introspect.hpp"
#include "render.hpp"
#include "simulation.hpp"

#include <algorithm>
#include <string>
#include <string_view>

namespace {
// Live-state anchor published for external readers (ArenaCheat). The anchor is
// a global so it lives in the ArenaLab image's data segment at a stable
// address while the game runs.
arena::ArenaLabStateAnchor g_activeArenaLabState;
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

    // Publish the anchor so external tools can locate the live Simulation by
    // scanning this process's image. Cleared on shutdown so readers can tell a
    // clean exit from a missing process apart.
    std::copy_n(arena::arenaLabStateMagic, 16, g_activeArenaLabState.tag);
    g_activeArenaLabState.versionField = arena::arenaLabStateVersion;
    g_activeArenaLabState.simulationAddress =
        reinterpret_cast<std::uintptr_t>(&simulation);

    double accumulator = 0;
    while (!WindowShouldClose()) {
        input.sample();
        accumulator += std::min(GetFrameTime(), 0.1f);
        while (accumulator >= arena::Simulation::tickSeconds) {
            simulation.tick(input.consume());
            accumulator -= arena::Simulation::tickSeconds;
        }
        arena::render(simulation, hudFont);
    }

    g_activeArenaLabState.simulationAddress = 0;

    UnloadFont(hudFont);
    EnableCursor();
    CloseWindow();
}
