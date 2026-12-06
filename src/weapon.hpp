#pragma once

namespace arena {

struct Weapon {
    static constexpr int capacity = 12;
    static constexpr int damage = 34;
    static constexpr float range = 60;

    int rounds{capacity};
    int reserve{60};
    float cooldown{}, reloadTime{};

    bool update(float dt, bool fire, bool reload);
};

} // namespace arena
