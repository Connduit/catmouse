#pragma once

#include <raylib.h>

namespace arena
{
enum class MemoryReadStatus;
enum class ObservationFreshness;
}

namespace arena::cheat
{
class Game;
class FeatureManager;
struct TargetProcess;
}

class Menu
{
public:
    Menu(Font font, const arena::cheat::Game& game, arena::cheat::FeatureManager& features);
    void update(bool canWrite);
    void draw(const arena::cheat::TargetProcess& process, arena::MemoryReadStatus readStatus,
              arena::ObservationFreshness freshness, bool canWrite) const;

private:
    void drawHeader(const arena::cheat::TargetProcess& process, arena::MemoryReadStatus readStatus,
                    arena::ObservationFreshness freshness, bool canWrite) const;
    void drawHealth(bool detected, bool live, bool canWrite) const;
    void drawAmmunition(bool detected, bool live, bool canWrite) const;
    void drawAimbot(bool detected, bool live, bool canWrite) const;
    void drawSnapshot() const;
    void drawCard(float y, const char* title, const char* value) const;
    void drawToggle(Rectangle bounds, bool on, bool canWrite) const;

    Font font_;
    const arena::cheat::Game& game_;
    arena::cheat::FeatureManager& features_;
};
