#include "arena_cheat_session.hpp"

#include <raylib.h>

#include <iostream>
#include <optional>
#include <string>

namespace {

constexpr Color background{17, 23, 32, 255};
constexpr Color panel{29, 38, 51, 255};
constexpr Color outline{58, 72, 90, 255};
constexpr Color text{234, 242, 248, 255};
constexpr Color muted{162, 180, 196, 255};
constexpr Color accent{125, 225, 189, 255};

constexpr Rectangle simulationButton{25, 104, 114, 36};
constexpr Rectangle debuggerButton{151, 104, 133, 36};
constexpr Rectangle sessionButton{296, 104, 157, 36};
constexpr Rectangle healthButton{350, 218, 88, 38};
constexpr Rectangle ammoButton{350, 296, 88, 38};

void label(Font font, const char* value, float x, float y, float size, Color color = text) {
    DrawTextEx(font, value, {x, y}, size, 0.5f, color);
}

void button(Font font, Rectangle bounds, const char* value, bool enabled, bool highlighted) {
    const bool hovered = enabled && CheckCollisionPointRec(GetMousePosition(), bounds);
    const Color fill = highlighted ? accent : hovered ? outline : panel;
    DrawRectangleRounded(bounds, 0.25f, 8, fill);
    const float width = MeasureTextEx(font, value, 18, 0.5f).x;
    label(font, value, bounds.x + (bounds.width - width) / 2, bounds.y + (bounds.height - 18) / 2,
          18, highlighted ? background : enabled ? text : muted);
}

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(478, 370, "ArenaCheat");
    if (!IsWindowReady()) {
        return 1;
    }
    SetTargetFPS(60);
    const std::string fontPath =
        std::string(GetApplicationDirectory()) + "AtkinsonHyperlegible-Regular.ttf";
    const Font font = LoadFontEx(fontPath.c_str(), 32, nullptr, 0);
    if (font.texture.id != GetFontDefault().texture.id) {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }

    std::optional<arena::ArenaCheatSession> session;
    bool debuggerMode = false;
    while (!WindowShouldClose()) {
        const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const auto hit = [&](Rectangle bounds) {
            return click && CheckCollisionPointRec(GetMousePosition(), bounds);
        };
        if (hit(simulationButton)) {
            debuggerMode = false;
        }
        if (hit(debuggerButton)) {
            debuggerMode = true;
            session.reset();
        }
        if (!debuggerMode && hit(sessionButton)) {
            if (session) {
                session.reset();
            } else {
                session.emplace(std::clog);
            }
        }
        if (session) {
            if (hit(healthButton)) {
                session->toggleHealth();
            }
            if (hit(ammoButton)) {
                session->toggleAmmo();
            }
            session->advance(GetFrameTime());
        }
        const bool health = session && session->infiniteHealth();
        const bool ammo = session && session->infiniteAmmo();
        const auto state = session ? session->state() : arena::ScenarioState{};

        BeginDrawing();
        ClearBackground(background);
        label(font, "ArenaCheat", 24, 21, 34);
        label(font, "ArenaLab scenario tests", 25, 60, 19, muted);

        button(font, simulationButton, "Simulation", true, !debuggerMode);
        button(font, debuggerButton, "Debugger", true, debuggerMode);
        button(font, sessionButton, session ? "Stop simulation" : "Start simulation",
               !debuggerMode, !debuggerMode && !session);

        const char* status = debuggerMode ? "Manual check in ArenaLab. No result recorded." :
                             session ? "Simulated values only" : "Start a simulated run to use the toggles.";
        label(font, status, 25, 153, 18, session ? accent : muted);
        DrawLine(25, 188, 453, 188, outline);

        DrawRectangleRounded({25, 202, 428, 70}, 0.14f, 8, panel);
        DrawRectangleRounded({25, 280, 428, 70}, 0.14f, 8, panel);
        label(font, "Infinite health", 40, 210, 23);
        label(font, session ? TextFormat("HP %d / %d", state.health, state.fullHealth) :
                    debuggerMode ? "External debugger required" : "HP unavailable",
              40, 239, 17, muted);
        label(font, "Infinite ammunition", 40, 288, 23);
        label(font, session ? TextFormat("Ammo %d / %d  +  %d reserve", state.rounds,
                                         state.capacity, state.reserve) :
                    debuggerMode ? "External debugger required" : "Ammo unavailable",
              40, 317, 17, muted);
        button(font, healthButton, health ? "On" : "Off", session.has_value(), health);
        button(font, ammoButton, ammo ? "On" : "Off", session.has_value(), ammo);
        EndDrawing();
    }
    UnloadFont(font);
    CloseWindow();
}
