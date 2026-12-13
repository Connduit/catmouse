#include "menu.hpp"

#include "features/feature_manager.hpp"
#include "game/game.hpp"
#include "game/arena_game_state.hpp"
#include "process/process_manager.hpp"

#include <cctype>
#include <string>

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
constexpr Rectangle signatureField{25, 112, 428, 50};
constexpr Rectangle offsetField{25, 207, 180, 50};
constexpr Rectangle speedField{25, 272, 180, 50};
constexpr Rectangle espToggle{230, 207, 100, 50};
constexpr Rectangle snaplineToggle{340, 207, 110, 50};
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
      signatureInput_(game.signaturePattern()),
      offsetInput_(std::to_string(game.signatureDisplacementOffset())),
      speedInput_(std::to_string(game.speedMultiplier())),
      espEnabled_(game.espEnabled()),
      snaplinesEnabled_(game.snaplinesEnabled())
{
}

// Map a left click inside a toggle button to the corresponding feature.
void Menu::update(bool canWrite)
{
    if (settings_)
    {
        if (IsKeyPressed(KEY_ESCAPE))
        {
            settings_ = false;
            return;
        }
        if (IsMouseButtonPressedUSE_BUTTON_LEFT))
        {
            const auto mouse = GetMousePosition();
            editingSignature_ = CheckCollisionPointRec(mouse, signatureField);
            editingSpeed_ = false;
            if (CheckCollisionPointRec(mouse, offsetField))
            {
                editingSignature_ = false;
            }
            if (CheckCollisionPointRec(mouse, saveButton))
            {
                try
                {
                    const auto offset = std::stoul(offsetInput_);
                    const float speedMultiplier = std::stof(speedInput_);
                    if (speedMultiplier <= 0.0f || speedMultiplier > 100.0f)
                    {
                        settingsMessage_ = "Speed must be between 0 and 100";
                        return;
                    }
                    if (game_.setSignature(signatureInput_, offset) &&
                        game_.saveSettings(espEnabled_, snaplinesEnabled_, speedMultiplier))
                    {
                        settingsMessage_ = "Saved signature settings";
                    }
                    else
                    {
                        settingsMessage_ = "Invalid signature";
                    }
                }
                catch (...)
                {
                    settingsMessage_ = "Invalid displacement offset";
                }
            }
            if (CheckCollisionPointRec(mouse, resetButton))
            {
                game_.resetSignature();
                game_.saveSignature();
                signatureInput_ = game_.signaturePattern();
                offsetInput_ = std::to_string(game_.signatureDisplacementOffset());
                speedInput_ = std::to_string(game_.speedMultiplier());
                espEnabled_ = game_.espEnabled();
                snaplinesEnabled_ = game_.snaplinesEnabled();
                settingsMessage_ = "Reset signature settings";
            }
            if (CheckCollisionPointRec(mouse, espToggle))
            {
                espEnabled_ = !espEnabled_;
                game_.saveSettings(espEnabled_, snaplinesEnabled_, game_.speedMultiplier());
            }
            if (CheckCollisionPointRec(mouse, snaplineToggle))
            {
                snaplinesEnabled_ = !snaplinesEnabled_;
                game_.saveSettings(espEnabled_, snaplinesEnabled_, game_.speedMultiplier());
            }
            if (CheckCollisionPointRec(mouse, speedField))
            {
                editingSignature_ = false;
                editingSpeed_ = true;
            }
            if (CheckCollisionPointRec(mouse, closeButton))
            {
                settings_ = false;
            }
        }
        if (IsKeyPressed(KEY_BACKSPACE))
        {
            std::string &input = editingSignature_ ? signatureInput_
                                 : editingSpeed_   ? speedInput_
                                                   : offsetInput_;
            if (!input.empty())
            {
                input.pop_back();
            }
        }
        for (int character = GetCharPressed(); character != 0; character = GetCharPressed())
        {
            if (character >= 32 && character <= 126)
            {
                std::string &input = editingSignature_ ? signatureInput_
                                     : editingSpeed_   ? speedInput_
                                                       : offsetInput_;
                if (input.size() < 256)
                {
                    input.push_back(static_cast<char>(character));
                }
            }
        }
        return;
    }

    if (IsKeyPressed(KEY_F2) ||
        (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
         CheckCollisionPointRec(GetMousePosition(), settingsButton)))
    {
        settings_ = true;
        editingSignature_ = true;
        editingSpeed_ = false;
        settingsMessage_.clear();
        return;
    }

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
    if (CheckCollisionPointRec(mouse, speedButton))
    {
        features_.toggle(FEATURE_ID::SPEED);
    }
}

// Draw the status and feature cards, and show state details when fresh.
void Menu::draw(const TargetProcess& process, ObservationStatus observationStatus,
                OBSERVATION_FRESHNESS freshness, bool canWrite) const
{
    if (settings_)
    {
        drawSettings();
        return;
    }
    ClearBackground(background);
    const bool detected = process.status == TARGET_STATUS::DETECTED;
    const bool live = freshness == OBSERVATION_FRESHNESS::VALID;
    drawHeader(process, observationStatus, freshness, canWrite);
    drawHealth(detected, live, canWrite);
    drawAmmunition(detected, live, canWrite);
    drawAimbot(detected, live, canWrite);
    drawSpeed(detected, live, canWrite);
    if (live)
    {
        drawState();
    }
    drawSettingsButton();
}

void Menu::drawSettings() const
{
    ClearBackground(background);
    label(font_, "ArenaCheat settings", 24, 24, 30);
    label(font_, "State signature", 25, 82, 17, muted);
    DrawRectangleRounded(signatureField, 0.12f, 8, panel);
    label(font_, signatureInput_.c_str(), 38, 128, 16,
          editingSignature_ ? text : muted);
    label(font_, "RIP-relative displacement offset", 25, 177, 17, muted);
    DrawRectangleRounded(offsetField, 0.12f, 8, panel);
    label(font_, offsetInput_.c_str(), 38, 223, 18,
          !editingSignature_ && !editingSpeed_ ? text : muted);
    label(font_, "Speed multiplier", speedField.x, speedField.y - 14, 17, muted);
    DrawRectangleRounded(speedField, 0.12f, 8, panel);
    label(font_, speedInput_.c_str(), speedField.x + 13, speedField.y + 16, 18,
          editingSpeed_ ? text : muted);
    button(font_, espToggle, espEnabled_ ? "ESP On" : "ESP Off", true, espEnabled_);
    button(font_, snaplineToggle, snaplinesEnabled_ ? "Lines On" : "Lines Off", true,
           snaplinesEnabled_);
    button(font_, saveButton, "Save", true, false);
    button(font_, resetButton, "Reset", true, false);
    button(font_, closeButton, "Close", true, false);
    label(font_, settingsMessage_.c_str(), 25, 396, 16, accent);
    label(font_, "Press Escape or click Close to leave settings", 25, 420, 16, muted);
}

void Menu::drawSettingsButton() const
{
    button(font_, settingsButton, "Settings", true, false);
}


// Choose status messages for the detected process and latest acquisition.
void Menu::drawHeader(const TargetProcess& process, ObservationStatus observationStatus,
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
        memoryStatus = "Live state is stale";
    }
    else if (detected)
    {
        memoryStatus = describe(observationStatus);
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

// Show the movement speed feature and its current availability.
void Menu::drawSpeed(bool detected, bool live, bool canWrite) const
{
    const char* value = 
        detected ? TextFormat("%.1fx movement speed", game_.speedMultiplier())
                 : "Speed unavailable";
    if (!live)
    {
        value = detected ? "Speed live read pending" : "Speed unavailable";
    }
    drawCard(396, "Movement speed", value);
    drawToggle(speedButton, features_.enabled(FEATURE_ID::SPEED), canWrite);
}

// Display position and convert view angles to degrees alongside the bot counts.
void Menu::drawState() const
{
    const auto& state = *game_.state();
    const auto& player = state.player;
    const auto& pos = player.position;
    label(font_, TextFormat("Pos %+.2f  %+.2f  %+.2f", pos.x, pos.y, pos.z),
          25, 400, 16, muted);
    label(font_, TextFormat("Yaw %+.1f  Pitch %+.1f  Roll %+.1f  Bots %d / %d", player.yaw * radToDeg, player.pitch * radToDeg, player.roll * radToDeg, state.bots.alive, state.bots.total),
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
