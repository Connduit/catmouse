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

class Menu {
public:
    Menu(Font font, arena::ArenaLabMonitor& monitor) : font_(font), monitor_(monitor) {}

    void run() {
        while (!WindowShouldClose()) {
            update();
            draw();
        }
    }

private:
    bool detected() const {
        return target_.status == arena::TargetStatus::detected;
    }

    bool live() const {
        return detected() && target_.memory.status == arena::MemoryReadStatus::ok;
    }

    bool canWrite() const {
        return live() && monitor_.writerAttached();
    }

    void update() {
        const double now = GetTime();
        if (now >= nextScan_) {
            target_ = monitor_.refresh();
            nextScan_ = now + 0.5;
        }

        if (!canWrite() || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            return;
        }
        const Vector2 mouse = GetMousePosition();
        if (CheckCollisionPointRec(mouse, healthButton)) {
            monitor_.setInfiniteHealth(!monitor_.infiniteHealth());
        }
        if (CheckCollisionPointRec(mouse, ammoButton)) {
            monitor_.setInfiniteAmmo(!monitor_.infiniteAmmo());
        }
    }

    void draw() const {
        BeginDrawing();
        ClearBackground(background);
        drawHeader();
        drawHealth();
        drawAmmunition();
        drawAimbotPlaceholder();
        if (live()) {
            drawSnapshot();
        }
        EndDrawing();
    }

    void drawHeader() const {
        const char* status = "ArenaLab not detected";
        if (target_.status == arena::TargetStatus::scanUnavailable) {
            status = "ArenaLab detection unavailable";
        } else if (detected()) {
            status = TextFormat("ArenaLab running (PID %u)", target_.pid);
        }

        const char* memoryStatus = "Read-only process detection";
        if (live()) {
            memoryStatus = canWrite() ? "Reading live memory" : "Live memory (read-only)";
        } else if (detected()) {
            memoryStatus = describe(target_.memory.status);
        }

        label(font_, "ArenaCheat", 24, 21, 34);
        label(font_, "Live game monitor", 25, 60, 19, muted);
        label(font_, status, 25, 98, 20, detected() ? accent : muted);
        label(font_, memoryStatus, 25, 124, 16, live() ? accent : muted);
        DrawLine(25, 151, 453, 151, outline);
    }

    void drawHealth() const {
        const char* value = detected() ? "HP live read pending" : "HP unavailable";
        if (live()) {
            value = TextFormat("HP %d / %d", target_.memory.snapshot.playerHealth,
                               arena::Vitality{}.health);
        }
        drawCard(162, "Player health", value);
        drawToggle(healthButton, monitor_.infiniteHealth());
    }

    void drawAmmunition() const {
        const char* value = detected() ? "Ammo live read pending" : "Ammo unavailable";
        if (live()) {
            value = TextFormat("Ammo %d / %d  +  %d reserve", target_.memory.snapshot.weaponRounds,
                               arena::Weapon::capacity, target_.memory.snapshot.weaponReserve);
        }
        drawCard(240, "Player ammunition", value);
        drawToggle(ammoButton, monitor_.infiniteAmmo());
    }

    void drawAimbotPlaceholder() const {
        drawCard(318, "Aimbot", "Aimbot UI Placeholder");
        button(font_, aimbotButton, "Unavailable", false, false);
    }

    void drawSnapshot() const {
        const auto& snapshot = target_.memory.snapshot;
        const auto& pos = snapshot.playerPosition;
        label(font_, TextFormat("Pos %+.2f  %+.2f  %+.2f", pos.x, pos.y, pos.z),
              25, 400, 16, muted);
        label(font_, TextFormat("Yaw %+.1f  Pitch %+.1f  Bots %d / %d",
                               snapshot.playerYaw * radToDeg, snapshot.playerPitch * radToDeg,
                               snapshot.botsAlive, snapshot.botsTotal),
              25, 422, 16, muted);
    }

    void drawCard(float y, const char* title, const char* value) const {
        DrawRectangleRounded({25, y, 428, 70}, 0.14f, 8, panel);
        label(font_, title, 40, y + 8, 23);
        label(font_, value, 40, y + 37, 17, muted);
    }

    void drawToggle(Rectangle bounds, bool on) const {
        const bool enabled = canWrite();
        button(font_, bounds, enabled ? (on ? "On" : "Off") : "N/A", enabled, on);
    }

    Font font_;
    arena::ArenaLabMonitor& monitor_;
    arena::TargetObservation target_;
    double nextScan_{};
};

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
    Menu menu(font, monitor);
    menu.run();

    UnloadFont(font);
    CloseWindow();
}
