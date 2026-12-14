#pragma once

#include "config.hpp"
#include "match.hpp"

#include <raylib.h>

namespace Arena
{

enum class MenuAction
{
    None,
    StartGame,
    ResumeGame,
    RestartGame,
    OpenSettings,
    MainMenu,
    Back,
    Quit
};

MenuAction updateMainMenu();
MenuAction updatePauseMenu();
MenuAction updateResults();
MenuAction updateSettings(ArenaConfig& config);
void drawMainMenu(Font font);
void drawPauseMenu(Font font);
void drawResults(Font font, MatchOutcome outcome, unsigned kills);
void drawSettings(Font font, const ArenaConfig& config);

} // namespace Arena
