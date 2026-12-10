#pragma once

#include <raylib.h>

namespace arena::cheat
{
class Game;
class FeatureManager;
}

class Menu
{
public:
    Menu(Font font, const arena::cheat::Game& game, arena::cheat::FeatureManager& features);
    void update();
    void draw() const;

private:
    void drawHeader() const;
    void drawHealth() const;
    void drawAmmunition() const;
    void drawAimbot() const;
    void drawSnapshot() const;
    void drawCard(float y, const char* title, const char* value) const;
    void drawToggle(Rectangle bounds, bool on) const;

    Font font_;
    const arena::cheat::Game& game_;
    arena::cheat::FeatureManager& features_;
};
