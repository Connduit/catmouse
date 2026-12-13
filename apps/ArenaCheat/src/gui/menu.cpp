#include <string>

#include "menu.hpp"

#include <charconv>
#include <cmath>

#include "features/feature_manager.hpp"
#include "game/game.hpp"
#include "game/arena_game_state.hpp"
#include "process/process_manager.hpp"

namespace
{

using Arena::ObservationStatus;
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
constexpr Rectangle speedButton{350, 409, 88, 38};
constexpr Rectangle settingsButton{350, 550, 88, 38};

constexpr Rectangle labelField{25, 112, 428, 50};
constexpr Rectangle frameField{25, 207, 180, 50};
constexpr Rectangle speedField{25, 272, 180, 50};
constexpr Rectangle overlayToggle{236, 207, 217, 50};
constexpr Rectangle snaplineToggle{236, 272, 217, 50};
constexpr Rectangle saveButton{25, 350, 120, 42};
constexpr Rectangle resetButton{160, 350, 120, 42};
constexpr Rectangle closeButton{295, 350, 120, 42};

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
const char* describe(Arena::ObservationStatus status)
{
    switch (status)
    {
    case Arena::ObservationStatus::OK:
        return "Reading live memory";
    case Arena::ObservationStatus::NOT_ATTACHED:
        return "Memory attach unavailable";
    case Arena::ObservationStatus::STATE_NOT_FOUND:
        return "Game state signature not found";
    case Arena::ObservationStatus::READ_FAILED:
        return "Memory read failed";
    }
    return "Memory status unknown";
}

} // namespace

// Store the font and borrow the game and feature manager from the application.
Menu::Menu(Font font, Arena::Cheat::Game& game, Arena::Cheat::FeatureManager& features)
    : font_(font), game_(game), features_(features),
      signatureInput_("Preview"), offsetInput_("0"), speedInput_("1")
{
}

// Map a left click inside a toggle button to the corresponding feature.
void Menu::update(bool canWrite)
{
    const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const Vector2 mouse = GetMousePosition();
    if (settings_)
    {
        // Live signature settings are unavailable in this panel.
        const auto hit = [&](Rectangle bounds) {
            return clicked && CheckCollisionPointRec(mouse, bounds);
        };
        if (IsKeyPressed(KEY_ESCAPE) || hit(closeButton))
        {
            settings_ = false;
            SetExitKey(KEY_ESCAPE);
            return;
        }
        if (hit(saveButton))
        {
            unsigned frame = 0;
            float speed = 0;
            const auto frameEnd = offsetInput_.data() + offsetInput_.size();
            const auto speedEnd = speedInput_.data() + speedInput_.size();
            const auto frameResult = std::from_chars(offsetInput_.data(), frameEnd, frame);
            const auto speedResult = std::from_chars(speedInput_.data(), speedEnd, speed);
            if (frameResult.ec != std::errc{} || frameResult.ptr != frameEnd)
            {
                settingsMessage_ = "Start frame must be a non-negative integer.";
            }
            else if (speedResult.ec != std::errc{} || speedResult.ptr != speedEnd ||
                     !std::isfinite(speed) || speed <= 0 || speed > 100)
            {
                settingsMessage_ = "Playback speed must be above 0 and at most 100.";
            }
            else
            {
                // TODO: Persist offline preview preferences across app restarts.
                    settingsMessage_ = "Preview settings validated for this session.";
            }
            return;
        }
        if (hit(resetButton))
        {
            signatureInput_ = "Preview";
            offsetInput_ = "0";
            speedInput_ = "1";
            espEnabled_ = false;
            snaplinesEnabled_ = false;
            editingSignature_ = true;
            editingSpeed_ = false;
            settingsMessage_ = "Defaults restored.";
            return;
        }
        if (hit(labelField))
        {
            editingSignature_ = true;
            editingSpeed_ = false;
        }
        else if (hit(frameField))
        {
            editingSignature_ = false;
            editingSpeed_ = false;
        }
        else if (hit(speedField))
        {
            editingSignature_ = false;
            editingSpeed_ = true;
        }
        else if (hit(overlayToggle))
        {
            // TODO: Show overlay and snapline preferences on a synthetic or replay preview.
            espEnabled_ = !espEnabled_;
            settingsMessage_.clear();
        }
        else if (hit(snaplineToggle))
        {
            snaplinesEnabled_ = !snaplinesEnabled_;
            settingsMessage_.clear();
        }

        // TODO: Add keyboard focus traversal and text cursor support for preview fields.
        auto& input = editingSignature_ ? signatureInput_
                    : editingSpeed_ ? speedInput_ : offsetInput_;
        if (IsKeyPressed(KEY_BACKSPACE) && !input.empty())
        {
            input.pop_back();
            settingsMessage_.clear();
        }
        for (int character = GetCharPressed(); character != 0; character = GetCharPressed())
        {
            if (character >= 32 && character <= 126 && input.size() < 256)
            {
                input.push_back(static_cast<char>(character));
                settingsMessage_.clear();
            }
        }
        return;
    }
    if (IsKeyPressed(KEY_F2) || (clicked && CheckCollisionPointRec(mouse, settingsButton)))
    {
        settings_ = true;
        editingSignature_ = true;
        editingSpeed_ = false;
        settingsMessage_.clear();
        SetExitKey(KEY_NULL);
        return;
    }
    if (!canWrite || !clicked)
    {
        return;
    }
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
    if (CheckCollisionPointRec(mouse, speedButton))
    {
        features_.toggle(FEATURE_ID::SPEED);
    }
}

// Draw the status and feature cards, and show snapshot details when fresh.
void Menu::draw(const TargetProcess& process, ObservationStatus readStatus,
                OBSERVATION_FRESHNESS freshness, bool canWrite) const
{
    ClearBackground(background);
    if (settings_)
    {
        drawSettings();
        return;
    }
    drawSettingsButton();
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

void Menu::drawSettingsButton() const
{
    button(font_, settingsButton, "Settings", true, false);
}

void Menu::drawSettings() const
{
    label(font_, "Preview settings", 24, 21, 34);
    label(font_, "For offline use. Live game settings are unavailable.", 25, 65, 16, muted);
    const auto field = [&](Rectangle bounds, const char* title, const std::string& value,
                           bool focused) {
        DrawRectangleRounded(bounds, 0.16f, 8, focused ? outline : panel);
        label(font_, title, bounds.x + 10, bounds.y + 5, 14, muted);
        BeginScissorMode(static_cast<int>(bounds.x) + 10, static_cast<int>(bounds.y) + 23,
                         static_cast<int>(bounds.width) - 20, 23);
        label(font_, value.c_str(), bounds.x + 10, bounds.y + 24, 18);
        EndScissorMode();
    };
    field(labelField, "Preview label", signatureInput_, editingSignature_);
    field(frameField, "Start frame", offsetInput_, !editingSignature_ && !editingSpeed_);
    field(speedField, "Playback speed", speedInput_, editingSpeed_);
    button(font_, overlayToggle, espEnabled_ ? "Overlay On" : "Overlay Off", true, espEnabled_);
    button(font_, snaplineToggle, snaplinesEnabled_ ? "Snaplines On" : "Snaplines Off", true, snaplinesEnabled_);
    button(font_, saveButton, "Save", true, false);
    button(font_, resetButton, "Reset", true, false);
    button(font_, closeButton, "Close", true, false);
    label(font_, settingsMessage_.c_str(), 25, 407, 16, muted);
}

// Choose status messages for the detected process and latest acquisition.
void Menu::drawHeader(const TargetProcess& process, ObservationStatus readStatus,
                      OBSERVATION_FRESHNESS freshness, bool canWrite) const
{
    const bool detected = process.status == TARGET_STATUS::DETECTED;
    const bool live = freshness == OBSERVATION_FRESHNESS::VALID;
    const char* status = "ArenaGame not detected";
    if (process.status == Arena::Cheat::TARGET_STATUS::SCAN_UNAVAILABLE)
    {
        status = "ArenaGame detection unavailable";
    }
    else if (detected)
    {
        status = TextFormat("ArenaGame running (PID %u)", process.pid);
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
        value = TextFormat("HP %d / %d", game_.state()->player.health,
                           game_.maximumHealth());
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
        const auto& weapon = game_.state()->weapon;
        value = TextFormat("Ammo %d / %d  +  %d reserve", weapon.rounds,
                           game_.magazineCapacity(), weapon.reserve);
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
    const auto& snapshot = *game_.state();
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
