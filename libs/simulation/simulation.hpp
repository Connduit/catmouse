#pragma once

#include "player.hpp"
#include "weapon.hpp"

#include <array>

namespace arena {

struct GameplayLedger {
    int health{Vitality{}.health};
    int rounds{Weapon::capacity};
    int reserve{Weapon{}.reserve};
};

class Simulation {
public:
    static constexpr double tickSeconds = 1.0 / 120.0;
    void tick(const Command& command);

    const Player& player() const { return player_; }
    const Weapon& weapon() const { return weapon_; }
    const auto& bots() const { return bots_; }
    const auto& solids() const { return solids_; }
    float hitIndicator() const { return hitIndicator_; }
    const GameplayLedger& gameplayLedger() const { return gameplayLedger_; }

private:
#ifdef ARENALAB_SECURITY_HARNESS
    friend class SecurityHarness;
    friend class ArenaLabMemoryReader;
#endif
    void firePlayerShot();
    void attackPlayer(Bot& bot);

    Player player_;
    Weapon weapon_;
    std::array<Bot, 4> bots_{
        Bot{{0, 0, -6}, 0}, Bot{{-7, 0, -4}, 0},
        Bot{{5, 0, -9}, 3}, Bot{{-6, 0, 2}, 2}
    };
    std::array<Box, 10> solids_{
        Box{{-15, -1, -15}, {15, 0, 15}},
        Box{{-15, 6, -15}, {15, 7, 15}},
        Box{{-15, 0, -15}, {15, 6, -14}},
        Box{{-15, 0, 14}, {15, 6, 15}},
        Box{{-15, 0, -14}, {-14, 6, 14}},
        Box{{14, 0, -14}, {15, 6, 14}},
        Box{{-3, 0, -2}, {-1, 2.6f, 1}},
        Box{{3, 0, 1}, {6, 1.1f, 3}},
        Box{{6, 0, -5}, {8, 2.8f, -3}},
        Box{{-10, 0, 6}, {-7, 1.0f, 8}},
    };
    float hitIndicator_{};
    GameplayLedger gameplayLedger_;
};

} // namespace arena
