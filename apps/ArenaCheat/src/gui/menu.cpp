#include "menu.hpp"

#include "entity.hpp"
#include "features/feature_manager.hpp"
#include "game/game.hpp"
#include "memory/memory_read_result.hpp"
#include "process/process_manager.hpp"
#include "weapon.hpp"

namespace
{

using arena::MemoryReadStatus;
using arena::ObservationFreshness;
using arena::cheat::FeatureId;
using arena::cheat::TargetProcess;
using arena::cheat::TargetStatus;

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

void label(Font font, const char* value, float x, float y, float size, Color color = text)
{
    DrawTextEx(font, value, {x, y}, size, 0.5f, color);
}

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

const char* describe(arena::MemoryReadStatus status)
{
    switch (status)
    {
    case arena::MemoryReadStatus::ok:
        return "Reading live memory";
    case arena::MemoryReadStatus::notAttached:
        return "Memory attach unavailable";
    case arena::MemoryReadStatus::anchorMissing:
        return "Live anchor not found";
    case arena::MemoryReadStatus::simulationUnbound:
        return "Simulation not yet published";
    case arena::MemoryReadStatus::readFailed:
        return "Memory read failed";
    }
    return "Memory status unknown";
}

} // namespace

Menu::Menu(Font font, const arena::cheat::Game& game, arena::cheat::FeatureManager& features)
    : font_(font), game_(game), features_(features)
{
}

void Menu::update(bool canWrite)
{
    if (!canWrite || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return;
    }
    const Vector2 mouse = GetMousePosition();
    if (CheckCollisionPointRec(mouse, healthButton))
    {
        features_.toggle(FeatureId::infiniteHealth);
    }
    if (CheckCollisionPointRec(mouse, ammoButton))
    {
        features_.toggle(FeatureId::infiniteAmmo);
    }
    if (CheckCollisionPointRec(mouse, aimbotButton))
    {
        features_.toggle(FeatureId::aimbot);
    }
}

void Menu::draw(const TargetProcess& process, MemoryReadStatus readStatus,
                ObservationFreshness freshness, bool canWrite) const
{
    ClearBackground(background);
    const bool detected = process.status == TargetStatus::detected;
    const bool live = freshness == ObservationFreshness::valid;
    drawHeader(process, readStatus, freshness, canWrite);
    drawHealth(detected, live, canWrite);
    drawAmmunition(detected, live, canWrite);
    drawAimbot(detected, live, canWrite);
    if (live)
    {
        drawSnapshot();
    }
}

void Menu::drawHeader(const TargetProcess& process, MemoryReadStatus readStatus,
                      ObservationFreshness freshness, bool canWrite) const
{
    const bool detected = process.status == TargetStatus::detected;
    const bool live = freshness == ObservationFreshness::valid;
    const char* status = "ArenaLab not detected";
    if (process.status == arena::cheat::TargetStatus::scanUnavailable)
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
    else if (freshness == arena::ObservationFreshness::stale)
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

void Menu::drawHealth(bool detected, bool live, bool canWrite) const
{
    const char* value = detected ? "HP live read pending" : "HP unavailable";
    if (live)
    {
        value = TextFormat("HP %d / %d", game_.snapshot()->player.health,
                           arena::Vitality{}.health);
    }
    drawCard(162, "Player health", value);
    drawToggle(healthButton, features_.enabled(FeatureId::infiniteHealth), canWrite);
}

void Menu::drawAmmunition(bool detected, bool live, bool canWrite) const
{
    const char* value = detected ? "Ammo live read pending" : "Ammo unavailable";
    if (live)
    {
        const auto& weapon = game_.snapshot()->weapon;
        value = TextFormat("Ammo %d / %d  +  %d reserve", weapon.rounds,
                           arena::Weapon::capacity, weapon.reserve);
    }
    drawCard(240, "Player ammunition", value);
    drawToggle(ammoButton, features_.enabled(FeatureId::infiniteAmmo), canWrite);
}

void Menu::drawAimbot(bool detected, bool live, bool canWrite) const
{
    const char* value = detected ? "Aimbot disabled" : "Aimbot unavailable";
    if (live && features_.enabled(FeatureId::aimbot))
    {
        value = "Aimbot enabled";
    }
    drawCard(318, "Aimbot", value);
    drawToggle(aimbotButton, features_.enabled(FeatureId::aimbot), canWrite);
}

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

void Menu::drawCard(float y, const char* title, const char* value) const
{
    DrawRectangleRounded({25, y, 428, 70}, 0.14f, 8, panel);
    label(font_, title, 40, y + 8, 23);
    label(font_, value, 40, y + 37, 17, muted);
}

void Menu::drawToggle(Rectangle bounds, bool on, bool canWrite) const
{
    button(font_, bounds, canWrite ? (on ? "On" : "Off") : "N/A", canWrite, on);
}
