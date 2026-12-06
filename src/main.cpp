#include "input.hpp"
#include "render.hpp"
#include "simulation.hpp"

#include <string>

#ifdef ARENALAB_SECURITY_HARNESS
#include "security_harness.hpp"
#include "security_overlay.hpp"

#include <iostream>
#endif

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
        std::string(GetApplicationDirectory()) + "AtkinsonHyperlegible-Regular.ttf";
    const Font hudFont = LoadFontEx(fontPath.c_str(), 32, nullptr, 0);
    if (hudFont.texture.id != GetFontDefault().texture.id) {
        SetTextureFilter(hudFont.texture, TEXTURE_FILTER_BILINEAR);
    }

    arena::InputBuffer input;
    arena::Simulation simulation;
#ifdef ARENALAB_SECURITY_HARNESS
    arena::SecurityHarness securityHarness(std::clog);
#endif
    double accumulator = 0;
    while (!WindowShouldClose()) {
        input.sample();
#ifdef ARENALAB_SECURITY_HARNESS
        arena::pollSecurityInput(securityHarness);
#endif
        accumulator += std::min(GetFrameTime(), 0.1f);
        while (accumulator >= arena::Simulation::tickSeconds) {
#ifdef ARENALAB_SECURITY_HARNESS
            securityHarness.tick(simulation, input.consume());
#else
            simulation.tick(input.consume());
#endif
            accumulator -= arena::Simulation::tickSeconds;
        }
        BeginDrawing();
        arena::render(simulation, hudFont);
#ifdef ARENALAB_SECURITY_HARNESS
        arena::drawSecurityOverlay(securityHarness, hudFont);
#endif
        EndDrawing();
    }
    UnloadFont(hudFont);
    EnableCursor();
    CloseWindow();
}
