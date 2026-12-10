#include "menu.hpp"

#include "entity.hpp"
#include "features/feature_manager.hpp"
#include "game/game.hpp"
#include "memory/memory_read_result.hpp"
#include "process/process_manager.hpp"
#include "weapon.hpp"

namespace
{

using Arena::MEMORY_READ_STATUS;
using Arena::OBSERVATION_FRESHNESS;
using Arena::Cheat::FEATURE_ID;
using Arena::Cheat::TargetProcess;
using Arena::Cheat::TARGET_STATUS;

constexpr Color background{17, 23, 32, 255};
constexpr Color panel{29, 38, 51, 255};
constexpr Color outline{58, 72, 90, 255};
constexpr Color text{234, 242, 248, 255};
constexpr Color muted{162, 180, 196, 255};
constexpr Color accent{125, 225, 189, 255};

constexpr Rectangle healthButton{350, 175, 88, 38};
constexpr Rectangle ammoButton{350, 253, 88, 38};
constexpr Rectangle aimbotButton{350, 331, 88, 38};

constexpr float radToDeg = 180.0f / 3.14159265f;

// Draw text at the given position with the menu spacing.
void label(Font font, const char* value, float x, float y, float size, Color color = text)
{
    DrawTextEx(font, value, {x, y}, size, 0.5f, color);
}

// Draw a rounded button with centered text and hover feedback.
void button(Font font, Rectangle bounds, const char* value, bool enabled, bool highlighted)
{
    const bool hovered = enabled && CheckCollisionPointRec(GetMousePosition(), bounds);
    const Color fill = highlighted ? accent : hovered ? outline
                                                      : panel;
    DrawRectangleRounded(bounds, 0.25f, 8, fill);
    const float width = MeasureTextEx(font, value, 18, 0.5f).x;
    label(font, value, bounds.x + (bounds.width - width) / 2, bounds.y + (bounds.height - 18) / 2,
          18, highlighted ? background : enabled ? text
                                                 : muted);
}

// Translate an acquisition status into text for the menu.
const char* describe(Arena::MEMORY_READ_STATUS status)
{
    switch (status)
    {
    case Arena::MEMORY_READ_STATUS::OK:
        return "Reading live memory";
    case Arena::MEMORY_READ_STATUS::NOT_ATTACHED:
        return "Memory attach unavailable";
    case Arena::MEMORY_READ_STATUS::ANCHOR_MISSING:
        return "Live anchor not found";
    case Arena::MEMORY_READ_STATUS::SIMULATION_UNBOUND:
        return "Simulation not yet published";
    case Arena::MEMORY_READ_STATUS::READ_FAILED:
        return "Memory read failed";
    }
    return "Memory status unknown";
}

} // namespace

// Store the font and borrow the game and feature manager from the application.
Menu::Menu(Font font, const Arena::Cheat::Game& game, Arena::Cheat::FeatureManager& features)
    : font_(font), game_(game), features_(features)
{
}

// Map a left click inside a toggle button to the corresponding feature.
void Menu::update(bool canWrite)
{
    if (!canWrite || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return;
    }
    const Vector2 mouse = GetMousePosition();
    if (CheckCollisionPointRec(mouse, healthButton))
    {
        features_.toggle(FEATURE_ID::INFINITE_HEALTH);
    }
    if (CheckCollisionPointRec(mouse, ammoButton))
    {
        features_.toggle(FEATURE_ID::INFINITE_AMMO);
    }
    if (CheckCollisionPointRec(mouse, aimbotButton))
    {
        features_.toggle(FEATURE_ID::AIMBOT);
    }
}

// Draw the status and feature cards, and show snapshot details when fresh.
void Menu::draw(const TargetProcess& process, MEMORY_READ_STATUS readStatus,
                OBSERVATION_FRESHNESS freshness, bool canWrite) const
{
    ClearBackground(background);
    const bool detected = process.status == TARGET_STATUS::DETECTED;
    const bool live = freshness == OBSERVATION_FRESHNESS::VALID;
    drawHeader(process, readStatus, freshness, canWrite);
    drawHealth(detected, live, canWrite);
    drawAmmunition(detected, live, canWrite);
    drawAimbot(detected, live, canWrite);
    if (live)
    {
        drawSnapshot();
    }
}

// Choose status messages for the detected process and latest acquisition.
void Menu::drawHeader(const TargetProcess& process, MEMORY_READ_STATUS readStatus,
                      OBSERVATION_FRESHNESS freshness, bool canWrite) const
{
    const bool detected = process.status == TARGET_STATUS::DETECTED;
    const bool live = freshness == OBSERVATION_FRESHNESS::VALID;
    const char* status = "ArenaLab not detected";
    if (process.status == Arena::Cheat::TARGET_STATUS::SCAN_UNAVAILABLE)
    {
        status = "ArenaLab detection unavailable";
    }
    else if (detected)
    {
        status = TextFormat("ArenaLab running (PID %u)", process.pid);
    }

    const char* memoryStatus = "Read-only process detection";
    if (live)
    {
        memoryStatus = canWrite ? "Reading live memory" : "Live memory (read-only)";
    }
    else if (freshness == Arena::OBSERVATION_FRESHNESS::STALE)
    {
        memoryStatus = "Live snapshot is stale";
    }
    else if (detected)
    {
        memoryStatus = describe(readStatus);
    }

    label(font_, "ArenaCheat", 24, 21, 34);
    label(font_, "Live game monitor", 25, 60, 19, muted);
    label(font_, status, 25, 98, 20, detected ? accent : muted);
    label(font_, memoryStatus, 25, 124, 16, live ? accent : muted);
    DrawLine(25, 151, 453, 151, outline);
}

// Show current and maximum health when the snapshot is valid.
void Menu::drawHealth(bool detected, bool live, bool canWrite) const
{
    const char* value = detected ? "HP live read pending" : "HP unavailable";
    if (live)
    {
        value = TextFormat("HP %d / %d", game_.snapshot()->player.health,
                           Arena::Vitality{}.health);
    }
    drawCard(162, "Player health", value);
    drawToggle(healthButton, features_.enabled(FEATURE_ID::INFINITE_HEALTH), canWrite);
}

// Show magazine rounds, capacity, and reserve rounds from a valid snapshot.
void Menu::drawAmmunition(bool detected, bool live, bool canWrite) const
{
    const char* value = detected ? "Ammo live read pending" : "Ammo unavailable";
    if (live)
    {
        const auto& weapon = game_.snapshot()->weapon;
        value = TextFormat("Ammo %d / %d  +  %d reserve", weapon.rounds,
                           Arena::Weapon::capacity, weapon.reserve);
    }
    drawCard(240, "Player ammunition", value);
    drawToggle(ammoButton, features_.enabled(FEATURE_ID::INFINITE_AMMO), canWrite);
}

// Show the configured aimbot state when live data is available.
void Menu::drawAimbot(bool detected, bool live, bool canWrite) const
{
    const char* value = detected ? "Aimbot disabled" : "Aimbot unavailable";
    if (live && features_.enabled(FEATURE_ID::AIMBOT))
    {
        value = "Aimbot enabled";
    }
    drawCard(318, "Aimbot", value);
    drawToggle(aimbotButton, features_.enabled(FEATURE_ID::AIMBOT), canWrite);
}

// Display position and convert view angles to degrees alongside the bot counts.
void Menu::drawSnapshot() const
{
    const auto& snapshot = *game_.snapshot();
    const auto& player = snapshot.player;
    const auto& pos = player.position;
    label(font_, TextFormat("Pos %+.2f  %+.2f  %+.2f", pos.x, pos.y, pos.z),
          25, 400, 16, muted);
    label(font_, TextFormat("Yaw %+.1f  Pitch %+.1f  Roll %+.1f  Bots %d / %d", player.yaw * radToDeg, player.pitch * radToDeg, player.roll * radToDeg, snapshot.bots.alive, snapshot.bots.total),
          25, 422, 16, muted);
}

// Lay out the title and value inside a rounded panel.
void Menu::drawCard(float y, const char* title, const char* value) const
{
    DrawRectangleRounded({25, y, 428, 70}, 0.14f, 8, panel);
    label(font_, title, 40, y + 8, 23);
    label(font_, value, 40, y + 37, 17, muted);
}

// Use N/A when writes are unavailable and On or Off when writable.
void Menu::drawToggle(Rectangle bounds, bool on, bool canWrite) const
{
    button(font_, bounds, canWrite ? (on ? "On" : "Off") : "N/A", canWrite, on);
}
