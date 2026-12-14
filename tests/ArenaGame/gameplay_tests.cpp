#include "arena_world.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>

using namespace Arena;

void check(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void tick(ArenaWorld& world, int count, const Command& command = {})
{
    for (int step = 0; step < count; ++step)
    {
        world.tick(command);
    }
}

int main()
{
    ArenaWorld walk;
    ArenaWorld sprint;
    tick(walk, 60, {.forward = 1});
    tick(sprint, 60, {.forward = 1, .sprint = true});
    check(sprint.player().position.z < walk.player().position.z, "Sprint should outrun walking");
    check(walk.bots()[0].position.x == walk.bots()[0].home.x, "Stationary bot should stay put");
    check(walk.bots()[2].position.x > walk.bots()[2].home.x, "Patrol bot should move");
    walk.tick({.jump = true});
    tick(walk, 30);
    check(walk.player().position.y > 0.5f, "Jump should lift the player");
    tick(walk, 100);
    check(walk.player().grounded && walk.player().position.y == 0, "Gravity should land on the floor");
    tick(walk, 480, {.forward = -1, .sprint = true});
    check(std::abs(walk.player().position.z - 13.67f) < 0.001f, "Back wall should stop the player");

    ArenaWorld shooting;
    check(shooting.visibleFromPlayer(shooting.bots()[0]), "Open sightline must be reported");
    const auto hit = shooting.tick({.fire = true});
    check(hit.shot && hit.hit, "An actual hitscan hit must report both events");
    check(shooting.bots()[0].life.health == 66 && shooting.weapon().rounds == 11,
          "A clear shot should damage the targeted bot and spend a round");
    tick(shooting, 48, {.fire = true});
    check(!shooting.bots()[0].life.alive(), "Three shots should defeat a bot");
    shooting.tick({.reload = true});
    tick(shooting, 155);
    check(shooting.weapon().rounds == 12 && shooting.weapon().reserve == 57,
          "Reload should transfer reserve rounds into the magazine");
    tick(shooting, 240);
    check(shooting.bots()[0].life.health == 100, "Bot should respawn at full health");

    ArenaWorld cover;
    tick(cover, 53, {.strafe = -1});
    tick(cover, 500, {.forward = 1});
    check(std::abs(cover.player().position.z - 1.33f) < 0.001f, "Obstacle should stop movement");
    check(!cover.visibleFromPlayer(cover.bots()[0]), "Solid cover must block visibility");
    const auto miss = cover.tick({.yawDelta = 0.28f, .fire = true});
    check(miss.shot && !miss.hit, "A blocked shot must only report the shot event");
    check(cover.bots()[0].life.health == 100 && cover.weapon().rounds == 11,
          "Obstacle should occlude the target while the shot spends ammunition");

    ArenaWorld respawn;
    tick(respawn, 185, {.forward = 1, .sprint = true});
    // Stand still inside enemy range and observe death followed by a reset.
    for (int step = 0; respawn.player().life.alive() && step < 2400; ++step)
    {
        respawn.tick({});
    }
    check(!respawn.player().life.alive(), "Nearby bots should be able to defeat the player");
    tick(respawn, 365);
    check(respawn.player().life.health == 100 && respawn.player().position.z == 10 &&
              respawn.weapon().rounds == Weapon::capacity,
          "Player should respawn with default state");

    respawn.tick({.forward = 1, .fire = true});
    respawn.reset();
    check(respawn.player().position.z == 10 && respawn.player().life.health == 100 &&
              respawn.weapon().rounds == Weapon::capacity && respawn.bots()[2].position.x == 5,
          "Reset should restore the complete default session");
}
