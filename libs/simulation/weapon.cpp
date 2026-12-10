#include "weapon.hpp"

#include <algorithm>

namespace Arena
{

bool Weapon::update(float dt, bool fire, bool reload)
{
    cooldown = std::max(0.0f, cooldown - dt);
    if (reloadTime > 0)
    {
        reloadTime = std::max(0.0f, reloadTime - dt);
        if (reloadTime > 0)
        {
            return false;
        }
        const int loaded = std::min(capacity - rounds, reserve);
        reserve -= loaded;
        rounds += loaded;
    }
    if ((reload || (fire && rounds == 0)) && rounds < capacity && reserve > 0)
    {
        reloadTime = 1.15f;
        return false;
    }
    if (fire && rounds > 0 && cooldown == 0)
    {
        --rounds;
        cooldown = 0.18f;
        return true;
    }
    return false;
}

} // namespace Arena
