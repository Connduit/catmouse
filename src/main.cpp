#include "input.hpp"
#include "render.hpp"
#include "simulation.hpp"

#include <string>

#ifdef ARENALAB_LIVE_TEST
#include "live_test_endpoint.hpp"

#include <exception>
#include <iostream>
#include <optional>
#include <string_view>
#endif

#ifdef ARENALAB_LIVE_TEST
int main(int argc, char** argv) {
    std::optional<arena::LiveTestEndpoint> liveTest;
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--test-port") {
            std::cerr << "Usage: ArenaLab [--test-port PORT]\n";
            return 2;
        }
        try {
            liveTest.emplace(arena::dev::parsePort(argv[2]));
            std::clog << "ArenaLab test endpoint listening on 127.0.0.1:" << argv[2] << '\n';
        } catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
            return 1;
        }
    }
#else
int main() {
#endif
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
    double accumulator = 0;
    while (!WindowShouldClose()) {
        input.sample();
        accumulator += std::min(GetFrameTime(), 0.1f);
        while (accumulator >= arena::Simulation::tickSeconds) {
            simulation.tick(input.consume());
            accumulator -= arena::Simulation::tickSeconds;
        }
#ifdef ARENALAB_LIVE_TEST
        if (liveTest) {
            liveTest->poll(simulation);
        }
#endif
        arena::render(simulation, hudFont);
    }
    UnloadFont(hudFont);
    EnableCursor();
    CloseWindow();
}
