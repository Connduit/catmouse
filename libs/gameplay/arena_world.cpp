#include "arena_world.hpp"

namespace Arena
{
namespace
{

float worldDistance(const auto& solids, Vec3 origin, Vec3 direction, float range)
{
    for (const Box& solid : solids)
    {
        if (const auto hit = rayDistance(origin, direction, solid, range))
        {
            range = *hit;
        }
    }
    return range;
}

} // namespace

void ArenaWorld::reset()
{
    player_ = Player{};
    weapon_ = Weapon{};
    bots_ = {
        Bot{{0, 0, -6}, 0}, Bot{{-7, 0, -4}, 0},
        Bot{{5, 0, -9}, 3}, Bot{{-6, 0, 2}, 2}};
    hitIndicator_ = 0;
    gameplayLedger_ = {};
}

TickEvents ArenaWorld::tick(const Command& command)
{
    TickEvents events;
    constexpr float dt = static_cast<float>(tickSeconds);
    hitIndicator_ = std::max(0.0f, hitIndicator_ - dt);
    for (Bot& bot : bots_)
    {
        bot.update(dt);
    }

    if (player_.life.readyToRespawn(dt))
    {
        events.respawned = true;
        player_ = Player{};
        weapon_ = Weapon{};
        gameplayLedger_ = {};
        for (Bot& bot : bots_)
        {
            bot.cooldown = std::max(bot.cooldown, 1.5f);
        }
    }
    if (!player_.life.alive())
    {
        return events;
    }

    player_.move(command, dt, solids_);
    const int oldReserve = weapon_.reserve;
    const bool fired = weapon_.update(dt, command.fire, command.reload);
    const auto transferred = static_cast<int>(std::clamp<long long>(
        static_cast<long long>(oldReserve) - weapon_.reserve, 0,
        std::min(Weapon::capacity - gameplayLedger_.rounds, gameplayLedger_.reserve)));
    gameplayLedger_.reserve -= transferred;
    gameplayLedger_.rounds += transferred;
    if (fired)
    {
        gameplayLedger_.rounds = std::max(0, gameplayLedger_.rounds - 1);
        events.shot = true;
        const auto shot = firePlayerShot();
        events.hit = shot.hit;
        events.botDefeated = shot.defeated;
    }
    for (Bot& bot : bots_)
    {
        attackPlayer(bot);
    }
    return events;
}

ArenaWorld::ShotResult ArenaWorld::firePlayerShot()
{
    const Vec3 origin = player_.eye();
    const Vec3 direction = player_.aim();
    float closest = worldDistance(solids_, origin, direction, Weapon::range);
    Bot* target = nullptr;
    for (Bot& bot : bots_)
    {
        if (!bot.life.alive())
        {
            continue;
        }
        const auto hit = rayDistance(origin, direction, bot.bounds(), closest);
        if (hit && *hit < closest)
        {
            closest = *hit;
            target = &bot;
        }
    }
    if (target)
    {
        target->life.damage(Weapon::damage);
        hitIndicator_ = 0.16f;
        return {.hit = true, .defeated = !target->life.alive()};
    }
    return {};
}

bool ArenaWorld::visibleFromPlayer(const Bot& bot) const
{
    if (!bot.life.alive())
    {
        return false;
    }
    const Vec3 eye = player_.eye();
    const Vec3 offset = (bot.bounds().min + bot.bounds().max) * 0.5f - eye;
    const float distance = std::hypot(offset.x, offset.y, offset.z);
    return distance > 0.001f && distance <= Weapon::range &&
           worldDistance(solids_, eye, offset * (1.0f / distance), distance) >= distance;
}

void ArenaWorld::attackPlayer(Bot& bot)
{
    if (!player_.life.alive() || !bot.life.alive() || bot.cooldown > 0)
    {
        return;
    }
    const Vec3 origin = bot.position + Vec3{0, 1.3f, 0};
    const Vec3 offset = player_.eye() - origin;
    const float distance = std::hypot(offset.x, offset.y, offset.z);
    if (distance > 12.0f || distance < 0.001f)
    {
        return;
    }
    if (worldDistance(solids_, origin, offset * (1.0f / distance), distance) >= distance)
    {
        player_.life.damage(8);
        gameplayLedger_.health = std::max(0, gameplayLedger_.health - 8);
        bot.cooldown = 1.25f;
    }
}

} // namespace Arena
