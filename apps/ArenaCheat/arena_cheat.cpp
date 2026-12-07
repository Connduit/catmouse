#include "arena_lab_monitor.hpp"
#include "entity.hpp"
#include "weapon.hpp"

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

constexpr Rectangle healthButton{350, 175, 88, 38};
constexpr Rectangle ammoButton{350, 253, 88, 38};
constexpr Rectangle aimbotButton{319, 331, 119, 38};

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
    InitWindow(478, 458, "ArenaCheat");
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
        const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const auto hit = [&](Rectangle bounds) {
            return click && CheckCollisionPointRec(GetMousePosition(), bounds);
        };

        const double now = GetTime();
        if (now >= nextScan) {
            target = monitor.refresh();
            nextScan = now + 0.5;
        }

        const bool detected = target.status == arena::TargetStatus::detected;
        const bool liveOk = detected &&
                            target.memory.status == arena::MemoryReadStatus::ok;
        const bool canWrite = liveOk && monitor.writerAttached();

        if (canWrite) {
            if (hit(healthButton)) {
                monitor.setInfiniteHealth(!monitor.infiniteHealth());
            }
            if (hit(ammoButton)) {
                monitor.setInfiniteAmmo(!monitor.infiniteAmmo());
            }
            if (hit(aimbotButton)) 
            {
                //monitor.setAimbot(!monitor.aimbot());
            }
        }

        const char* status = "ArenaLab not detected";
        if (target.status == arena::TargetStatus::scanUnavailable) {
            status = "ArenaLab detection unavailable";
        } else if (detected) {
            status = TextFormat("ArenaLab running (PID %u)", target.pid);
        }

        const char* memStatus = "Read-only process detection";
        if (liveOk) {
            memStatus = monitor.writerAttached() ? "Reading live memory" :
                        "Live memory (read-only)";
        } else if (detected) {
            memStatus = describe(target.memory.status);
        }

        BeginDrawing();
        ClearBackground(background);
        label(font, "ArenaCheat", 24, 21, 34);
        label(font, "Live game monitor", 25, 60, 19, muted);
        label(font, status, 25, 98, 20, detected ? accent : muted);
        label(font, memStatus, 25, 124, 16, liveOk ? accent : muted);
        DrawLine(25, 151, 453, 151, outline);

        DrawRectangleRounded({25, 162, 428, 70}, 0.14f, 8, panel);
        label(font, "Player health", 40, 170, 23);
        const char* healthText;
        if (liveOk) {
            healthText = TextFormat("HP %d / %d",
                                    target.memory.snapshot.playerHealth,
                                    arena::Vitality{}.health);
        } else if (detected) {
            healthText = "HP live read pending";
        } else {
            healthText = "HP unavailable";
        }
        label(font, healthText, 40, 199, 17, muted);
        button(font, healthButton,
               canWrite ? (monitor.infiniteHealth() ? "On" : "Off") : "N/A",
               canWrite, monitor.infiniteHealth());

        DrawRectangleRounded({25, 240, 428, 70}, 0.14f, 8, panel);
        label(font, "Player ammunition", 40, 248, 23);
        const char* ammoText;
        if (liveOk) {
            ammoText = TextFormat("Ammo %d / %d  +  %d reserve",
                                  target.memory.snapshot.weaponRounds,
                                  arena::Weapon::capacity,
                                  target.memory.snapshot.weaponReserve);
        } else if (detected) {
            ammoText = "Ammo live read pending";
        } else {
            ammoText = "Ammo unavailable";
        }
        label(font, ammoText, 40, 277, 17, muted);
        button(font, ammoButton,
               canWrite ? (monitor.infiniteAmmo() ? "On" : "Off") : "N/A",
               canWrite, monitor.infiniteAmmo());

        DrawRectangleRounded({25, 318, 428, 70}, 0.14f, 8, panel);
        label(font, "Aimbot", 40, 326, 23);
        const char* aimbotText;
        aimbotText = "Aimbot UI Placeholder";
        label(font, aimbotText, 40, 355, 17, muted);
        button(font, aimbotButton, "Unavailable", canWrite, true);


        /*
        button(font, aimbotButton,
               canWrite ? (monitor.aimbot() ? "On" : "Off") : "N/A",
               canWrite, monitor.aimbot());
        */

        if (liveOk) {
            const auto& pos = target.memory.snapshot.playerPosition;
            label(font, TextFormat("Pos %+.2f  %+.2f  %+.2f", pos.x, pos.y, pos.z),
                  25, 400, 16, muted);
            label(font, TextFormat("Yaw %+.1f  Pitch %+.1f  Bots %d / %d",
                                   target.memory.snapshot.playerYaw * radToDeg,
                                   target.memory.snapshot.playerPitch * radToDeg,
                                   target.memory.snapshot.botsAlive,
                                   target.memory.snapshot.botsTotal),
                  25, 422, 16, muted);
        }

        EndDrawing();
    }
    UnloadFont(font);
    CloseWindow();
}
