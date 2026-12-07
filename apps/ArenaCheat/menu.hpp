#pragma once

#include "arena_lab_monitor.hpp"

#include <raylib.h>

class Menu {
public:
    Menu(Font font, arena::ArenaLabMonitor& monitor);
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
    void drawAimbotPlaceholder() const;
    void drawSnapshot() const;
    void drawCard(float y, const char* title, const char* value) const;
    void drawToggle(Rectangle bounds, bool on) const;

    Font font_;
    arena::ArenaLabMonitor& monitor_;
    arena::TargetObservation target_;
    double nextScan_{};
};
