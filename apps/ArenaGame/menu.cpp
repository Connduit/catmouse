#include "menu.hpp"

namespace Arena
{
namespace
{

struct Button
{
    Rectangle bounds;
    const char* label;
};

constexpr Color background{18, 24, 34, 255};
constexpr Color button{48, 64, 84, 255};
constexpr Color buttonHover{74, 105, 126, 255};
constexpr Color accent{102, 210, 190, 255};

bool clicked(Button item)
{
    return CheckCollisionPointRec(GetMousePosition(), item.bounds) &&
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void drawText(Font font, const char* text, float x, float y, float size, Color color = RAYWHITE)
{
    DrawTextEx(font, text, {x, y}, size, 0.5f, color);
}

void drawButton(Font font, Button item)
{
    const bool hovered = CheckCollisionPointRec(GetMousePosition(), item.bounds);
    DrawRectangleRounded(item.bounds, 0.12f, 8, hovered ? buttonHover : button);
    const float width = MeasureTextEx(font, item.label, 24, 0.5f).x;
    drawText(font, item.label, item.bounds.x + (item.bounds.width - width) / 2,
             item.bounds.y + 13, 24);
}

void drawHeader(Font font, const char* title, const char* subtitle)
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    ClearBackground(background);
    DrawCircle(width - 90, 90, 170, {39, 81, 92, 90});
    DrawCircle(90, height - 30, 190, {42, 53, 82, 100});
    drawText(font, title, 74, 58, 46, accent);
    drawText(font, subtitle, 78, 116, 18, LIGHTGRAY);
}

} // namespace

MenuAction updateMainMenu()
{
    if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_ENTER))
    {
        return MenuAction::StartGame;
    }
    if (IsKeyPressed(KEY_TWO))
    {
        return MenuAction::OpenSettings;
    }
    if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_ESCAPE))
    {
        return MenuAction::Quit;
    }

    const int center = GetScreenWidth() / 2;
    if (clicked({{center - 150, 220, 300, 54}, "Start Game"}))
    {
        return MenuAction::StartGame;
    }
    if (clicked({{center - 150, 290, 300, 54}, "Settings"}))
    {
        return MenuAction::OpenSettings;
    }
    if (clicked({{center - 150, 360, 300, 54}, "Quit"}))
    {
        return MenuAction::Quit;
    }
    return MenuAction::None;
}

MenuAction updatePauseMenu()
{
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_ENTER))
    {
        return MenuAction::ResumeGame;
    }
    if (IsKeyPressed(KEY_TWO))
    {
        return MenuAction::OpenSettings;
    }
    if (IsKeyPressed(KEY_THREE))
    {
        return MenuAction::MainMenu;
    }
    if (IsKeyPressed(KEY_FOUR))
    {
        return MenuAction::Quit;
    }

    const int center = GetScreenWidth() / 2;
    if (clicked({{center - 150, 210, 300, 54}, "Resume"}))
    {
        return MenuAction::ResumeGame;
    }
    if (clicked({{center - 150, 280, 300, 54}, "Settings"}))
    {
        return MenuAction::OpenSettings;
    }
    if (clicked({{center - 150, 350, 300, 54}, "Main menu"}))
    {
        return MenuAction::MainMenu;
    }
    if (clicked({{center - 150, 420, 300, 54}, "Quit"}))
    {
        return MenuAction::Quit;
    }
    return MenuAction::None;
}

MenuAction updateSettings(ArenaConfig& config)
{
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_B))
    {
        return MenuAction::Back;
    }

    const int center = GetScreenWidth() / 2;
    if (clicked({{center - 150, 238, 300, 48}, "Mouse sensitivity"}))
    {
        config.mouseSensitivity = config.mouseSensitivity >= 0.01f ? 0.0025f : config.mouseSensitivity + 0.0025f;
    }
    if (clicked({{center - 150, 300, 300, 48}, "Invert mouse Y"}))
    {
        config.invertMouseY = !config.invertMouseY;
    }
    if (clicked({{center - 150, 362, 300, 48}, "Telemetry"}))
    {
        config.telemetryEnabled = !config.telemetryEnabled;
    }
    if (clicked({{center - 150, 450, 300, 54}, "Back"}))
    {
        return MenuAction::Back;
    }
    return MenuAction::None;
}

MenuAction updateResults()
{
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_TWO))
    {
        return MenuAction::MainMenu;
    }
    if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_ENTER))
    {
        return MenuAction::RestartGame;
    }
    if (IsKeyPressed(KEY_THREE))
    {
        return MenuAction::Quit;
    }

    const int center = GetScreenWidth() / 2;
    if (clicked({{center - 150, 300, 300, 54}, "Play again"}))
    {
        return MenuAction::RestartGame;
    }
    if (clicked({{center - 150, 370, 300, 54}, "Main menu"}))
    {
        return MenuAction::MainMenu;
    }
    if (clicked({{center - 150, 440, 300, 54}, "Quit"}))
    {
        return MenuAction::Quit;
    }
    return MenuAction::None;
}

void drawMainMenu(Font font)
{
    drawHeader(font, "ARENA GAME", "A small, fixed-timestep FPS playground");
    const int center = GetScreenWidth() / 2;
    drawButton(font, {{center - 150, 220, 300, 54}, "START GAME"});
    drawButton(font, {{center - 150, 290, 300, 54}, "SETTINGS"});
    drawButton(font, {{center - 150, 360, 300, 54}, "QUIT"});
    drawText(font, "1  Start game    2  Settings    3  Quit", center - 170, 450, 16, LIGHTGRAY);
}

void drawPauseMenu(Font font)
{
    drawHeader(font, "PAUSED", "The arena is waiting for you");
    const int center = GetScreenWidth() / 2;
    drawButton(font, {{center - 150, 210, 300, 54}, "RESUME"});
    drawButton(font, {{center - 150, 280, 300, 54}, "SETTINGS"});
    drawButton(font, {{center - 150, 350, 300, 54}, "MAIN MENU"});
    drawButton(font, {{center - 150, 420, 300, 54}, "QUIT"});
    drawText(font, "1  Resume    2  Settings    3  Main menu    4  Quit",
             center - 205, 510, 16, LIGHTGRAY);
}

void drawResults(Font font, MatchOutcome outcome, unsigned kills)
{
    const bool victory = outcome == MatchOutcome::Victory;
    drawHeader(font, victory ? "VICTORY" : "TIME UP", victory
                                                   ? "You reached the kill target"
                                                   : "The match ended before you reached the target");
    const int center = GetScreenWidth() / 2;
    drawText(font, TextFormat("Final kills: %u / %u", kills, Match::killTarget),
             center - 120, 210, 24, accent);
    drawButton(font, {{center - 150, 300, 300, 54}, "PLAY AGAIN"});
    drawButton(font, {{center - 150, 370, 300, 54}, "MAIN MENU"});
    drawButton(font, {{center - 150, 440, 300, 54}, "QUIT"});
    drawText(font, "1  Play again    2  Main menu    3  Quit",
             center - 165, 530, 16, LIGHTGRAY);
}

void drawSettings(Font font, const ArenaConfig& config)
{
    drawHeader(font, "SETTINGS", "Changes are saved beside ArenaGame.exe");
    const int center = GetScreenWidth() / 2;
    drawButton(font, {{center - 150, 238, 300, 48}, "Mouse sensitivity"});
    drawButton(font, {{center - 150, 300, 300, 48}, "Invert mouse Y"});
    drawButton(font, {{center - 150, 362, 300, 48}, "Telemetry"});
    drawText(font, TextFormat("%.4f", config.mouseSensitivity), center + 170, 251, 20, accent);
    drawText(font, config.invertMouseY ? "ON" : "OFF", center + 170, 313, 20, accent);
    drawText(font, config.telemetryEnabled ? "ON" : "OFF", center + 170, 375, 20, accent);
    drawButton(font, {{center - 150, 450, 300, 54}, "BACK"});
    drawText(font, "Click an option to change it    Esc/B  Back", center - 170, 530, 16, LIGHTGRAY);
}

} // namespace Arena
