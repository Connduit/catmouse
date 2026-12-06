#include "arena_cheat_session.hpp"
#include "arena_lab_monitor.hpp"
#include "entity.hpp"
#include "weapon.hpp"

#include <raylib.h>

#include <cmath>
#include <fstream>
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
constexpr Rectangle liveButton{151, 104, 133, 36};
constexpr Rectangle sessionButton{296, 104, 157, 36};
constexpr Rectangle healthButton{350, 218, 88, 38};
constexpr Rectangle ammoButton{350, 296, 88, 38};

constexpr float radToDeg = 180.0f / 3.14159265f;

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

const char* describe(arena::MemoryReadStatus status) {
    switch (status) {
    case arena::MemoryReadStatus::ok: return "Reading live memory";
    case arena::MemoryReadStatus::notAttached: return "Memory attach unavailable";
    case arena::MemoryReadStatus::anchorMissing: return "Live anchor not found";
    case arena::MemoryReadStatus::simulationUnbound: return "Simulation not yet published";
    case arena::MemoryReadStatus::readFailed: return "Memory read failed";
    }
    return "Memory status unknown";
}

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(478, 430, "ArenaCheat");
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
    std::optional<arena::ArenaCheatSession> session;
    bool liveMode = false;
    while (!WindowShouldClose()) {
        const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const auto hit = [&](Rectangle bounds) {
            return click && CheckCollisionPointRec(GetMousePosition(), bounds);
        };
        if (hit(simulationButton)) {
            liveMode = false;
        }
        if (hit(liveButton)) {
            liveMode = true;
            nextScan = 0;
            session.reset();
        }
        if (!liveMode && hit(sessionButton)) {
            if (session) {
                session.reset();
            } else {
                session.emplace(log);
            }
        }
        const double now = GetTime();
        if (now >= nextScan) {
            target = monitor.refresh();
            nextScan = now + 0.5;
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
        const bool detected = target.status == arena::TargetStatus::detected;
        const bool liveOk = liveMode && detected &&
                            target.memory.status == arena::MemoryReadStatus::ok;

        BeginDrawing();
        ClearBackground(background);
        label(font, "ArenaCheat", 24, 21, 34);
        label(font, "ArenaLab scenario tests", 25, 60, 19, muted);

        button(font, simulationButton, "Simulation", true, !liveMode);
        button(font, liveButton, "Live game", true, liveMode);
        button(font, sessionButton, liveMode ? "Read-only" :
               session ? "Stop simulation" : "Start simulation",
               !liveMode, !liveMode && !session);

        if (liveMode) {
            const char* status = "ArenaLab not detected";
            if (target.status == arena::TargetStatus::scanUnavailable) {
                status = "ArenaLab detection unavailable";
            } else if (detected) {
                status = TextFormat("ArenaLab running (PID %u)", target.pid);
            }
            label(font, status, 25, 147, 18, detected ? accent : muted);
            const char* memoryStatus = detected ? describe(target.memory.status) :
                                                  "Live testing unavailable";
            label(font, memoryStatus, 25, 168, 16,
                  liveOk ? accent : muted);
        } else {
            label(font, session ? "Simulated values only" : "Start a simulated run to use the toggles.",
                  25, 153, 18, session ? accent : muted);
        }
        DrawLine(25, 188, 453, 188, outline);

        DrawRectangleRounded({25, 202, 428, 70}, 0.14f, 8, panel);
        DrawRectangleRounded({25, 280, 428, 70}, 0.14f, 8, panel);
        label(font, "Infinite health", 40, 210, 23);
        const char* healthText;
        if (session) {
            healthText = TextFormat("HP %d / %d", state.health, state.fullHealth);
        } else if (liveOk) {
            healthText = TextFormat("HP %d / %d (live)",
                                    target.memory.snapshot.playerHealth,
                                    arena::Vitality{}.health);
        } else if (liveMode) {
            healthText = "HP live read pending";
        } else {
            healthText = "HP unavailable";
        }
        label(font, healthText, 40, 239, 17, muted);

        label(font, "Infinite ammunition", 40, 288, 23);
        const char* ammoText;
        if (session) {
            ammoText = TextFormat("Ammo %d / %d  +  %d reserve", state.rounds,
                                  state.capacity, state.reserve);
        } else if (liveOk) {
            ammoText = TextFormat("Ammo %d / %d  +  %d reserve (live)",
                                  target.memory.snapshot.weaponRounds,
                                  arena::Weapon::capacity,
                                  target.memory.snapshot.weaponReserve);
        } else if (liveMode) {
            ammoText = "Ammo live read pending";
        } else {
            ammoText = "Ammo unavailable";
        }
        label(font, ammoText, 40, 317, 17, muted);

        if (liveOk) {
            const auto& pos = target.memory.snapshot.playerPosition;
            label(font, TextFormat("Pos %+.2f  %+.2f  %+.2f", pos.x, pos.y, pos.z),
                  40, 362, 16, muted);
            label(font, TextFormat("Yaw %+.1f  Pitch %+.1f  Bots %d / %d",
                                   target.memory.snapshot.playerYaw * radToDeg,
                                   target.memory.snapshot.playerPitch * radToDeg,
                                   target.memory.snapshot.botsAlive,
                                   target.memory.snapshot.botsTotal),
                  40, 384, 16, muted);
        } else if (liveMode) {
            label(font, "Live state read-only", 40, 362, 16, muted);
        }

        button(font, healthButton, liveMode ? "N/A" : health ? "On" : "Off",
               session.has_value(), health);
        button(font, ammoButton, liveMode ? "N/A" : ammo ? "On" : "Off",
               session.has_value(), ammo);
        EndDrawing();
    }
    UnloadFont(font);
    CloseWindow();
}
