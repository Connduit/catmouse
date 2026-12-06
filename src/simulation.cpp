#include "simulation.hpp"

namespace arena {
namespace {

float worldDistance(const auto& solids, Vec3 origin, Vec3 direction, float range) {
    for (const Box& solid : solids) {
        if (const auto hit = rayDistance(origin, direction, solid, range)) {
            range = *hit;
        }
    }
    return range;
}

} // namespace

void Simulation::tick(const Command& command) {
    constexpr float dt = static_cast<float>(tickSeconds);
    hitIndicator_ = std::max(0.0f, hitIndicator_ - dt);
    for (Bot& bot : bots_) {
        bot.update(dt);
    }

    if (player_.life.readyToRespawn(dt)) {
        player_ = Player{};
        weapon_ = Weapon{};
        for (Bot& bot : bots_) {
            bot.cooldown = std::max(bot.cooldown, 1.5f);
        }
    }
    if (!player_.life.alive()) {
        return;
    }

    player_.move(command, dt, solids_);
    if (weapon_.update(dt, command.fire, command.reload)) {
        firePlayerShot();
    }
    for (Bot& bot : bots_) {
        attackPlayer(bot);
    }
}

void Simulation::firePlayerShot() {
    const Vec3 origin = player_.eye();
    const Vec3 direction = player_.aim();
    float closest = worldDistance(solids_, origin, direction, Weapon::range);
    Bot* target = nullptr;
    for (Bot& bot : bots_) {
        if (!bot.life.alive()) {
            continue;
        }
        const auto hit = rayDistance(origin, direction, bot.bounds(), closest);
        if (hit && *hit < closest) {
            closest = *hit;
            target = &bot;
        }
    }
    if (target) {
        target->life.damage(Weapon::damage);
        hitIndicator_ = 0.16f;
    }
}

void Simulation::attackPlayer(Bot& bot) {
    if (!player_.life.alive() || !bot.life.alive() || bot.cooldown > 0) {
        return;
    }
    const Vec3 origin = bot.position + Vec3{0, 1.3f, 0};
    const Vec3 offset = player_.eye() - origin;
    const float distance = std::hypot(offset.x, offset.y, offset.z);
    if (distance > 12.0f || distance < 0.001f) {
        return;
    }
    if (worldDistance(solids_, origin, offset * (1.0f / distance), distance) >= distance) {
        player_.life.damage(8);
        bot.cooldown = 1.25f;
    }
}

} // namespace arena
