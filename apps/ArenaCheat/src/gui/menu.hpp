#pragma once

#include "core/application.hpp"

#include <raylib.h>

class Menu {
public:
    Menu(Font font, arena::cheat::LiveGameSession& session, arena::cheat::SessionLog& log);
    void run();

private:
    bool detected() const;
    bool live() const;
    bool canWrite() const;
    void update();
    void draw() const;
    void drawHeader() const;
    void drawHealth() const;
    void drawAmmunition() const;
    void drawAimbot() const;
    void drawSnapshot() const;
    void drawCard(float y, const char* title, const char* value) const;
    void drawToggle(Rectangle bounds, bool on) const;

    Font font_;
    arena::cheat::LiveGameSession& session_;
    arena::cheat::SessionLog& log_;
    arena::cheat::TargetObservation target_;
    double nextScan_{};
};
