#include "input.hpp"
#include "render.hpp"
#include "simulation.hpp"

#include <raylib.h>

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "ArenaLab");
    if (!IsWindowReady()) {
        return 1;
    }
    SetWindowMinSize(400, 300);
    DisableCursor();
    SetTargetFPS(120);

    arena::InputBuffer input;
    arena::Simulation simulation;
    double accumulator = 0;
    while (!WindowShouldClose()) {
        input.sample();
        accumulator += std::min(GetFrameTime(), 0.1f);
        while (accumulator >= arena::Simulation::tickSeconds) {
            simulation.tick(input.consume());
            accumulator -= arena::Simulation::tickSeconds;
        }
        arena::render(simulation);
    }
    EnableCursor();
    CloseWindow();
}
