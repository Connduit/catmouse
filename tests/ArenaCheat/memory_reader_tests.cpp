#include "game/game.hpp"
#include "introspect.hpp"
#include "memory/memory.hpp"
#include "arena_world.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string_view>

#include <windows.h>

namespace
{

void check(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

using namespace Arena;

// The reader scans the target executable module for the anchor. For the test we
// declare the anchor as a global in this test binary and scan the current
// process so the cross-process read path is exercised against itself.
volatile ArenaGameStateAnchor g_testAnchor{
    .versionField = arenaGameStateVersion,
};

std::filesystem::path currentExecutable()
{
    wchar_t path[32768] = {};
    GetModuleFileNameW(nullptr, path, 32768);
    return std::filesystem::path(path);
}

std::uint32_t currentPid()
{
    return GetCurrentProcessId();
}

} // namespace

int main()
{
    const ArenaGameState empty;
    check(empty.player.health == 0 && empty.weapon.rounds == 0 && empty.bots.total == 0 &&
              empty.metadata.freshnessAt(ObservationMetadata::Clock::now()) == OBSERVATION_FRESHNESS::UNAVAILABLE,
          "Default state is unavailable");
    const ObservationResult uninitialized;
    check(uninitialized.status == ObservationStatus::NOT_ATTACHED && !uninitialized.state,
          "Default read result must report a disconnected reader");
    Arena::Cheat::Game game;
    check(game.freshnessAt() == OBSERVATION_FRESHNESS::UNAVAILABLE,
          "Game must start without a current observation");

    ArenaWorld world;
    for (std::size_t i = 0; i < sizeof(arenaGameStateMagic); ++i)
    {
        g_testAnchor.tag[i] = arenaGameStateMagic[i];
    }
    g_testAnchor.worldAddress = reinterpret_cast<std::uintptr_t>(&world);

    // Move and fire so the state has non-default values to verify.
    world.tick({.forward = 1, .sprint = true});
    world.tick({.fire = true});
    const int expectedHealth = world.player().life.health;
    const int expectedRounds = world.weapon().rounds;
    const int expectedReserve = world.weapon().reserve;
    const float expectedZ = world.player().position.z;
    check(expectedRounds == Weapon::capacity - 1, "Baseline shot must consume one round");

    Memory reader;
    check(reader.attach(currentPid(), currentExecutable()),
          "Self-attach must succeed for the memory reader test");

    ObservationResult result = reader.refresh();
    check(result.status == ObservationStatus::OK && result.state,
          "Reader must produce a state from the current process");
    check(result.state->player.health == expectedHealth,
          "Observed health must match the live simulation");
    check(result.state->weapon.rounds == expectedRounds,
          "Observed rounds must match the live simulation");
    check(result.state->weapon.reserve == expectedReserve,
          "Observed reserve must match the live simulation");
    check(result.state->bots.total == 4, "Observed state must report four bots");
    check(result.state->bots.states.size() == world.bots().size() &&
              std::abs(result.state->bots.states.front().position.x -
                       world.bots().front().position.x) < 0.001f,
          "Observed state must preserve bot positions");
    check(std::abs(result.state->player.position.z - expectedZ) < 0.001f,
          "Observed position must match the live simulation");

    const auto first = result.state->metadata;
    game.update(result.state);
    check(first.sequence == 1 && game.freshnessAt(first.observedAt) == OBSERVATION_FRESHNESS::VALID &&
              game.freshnessAt(first.observedAt + std::chrono::seconds(1)) == OBSERVATION_FRESHNESS::STALE,
          "A successful read starts fresh and ages into stale");
    check(game.freshnessAt(first.observedAt - std::chrono::milliseconds(1)) ==
              OBSERVATION_FRESHNESS::UNAVAILABLE,
          "A time before capture cannot be fresh");

    // Let the weapon cooldown expire before firing a second shot.
    while (world.weapon().cooldown > 0.0f)
    {
        world.tick({});
    }
    world.tick({.fire = true});
    check(reader.connect(currentPid(), currentExecutable()),
          "Connecting to the same process must reuse the attachment");
    result = reader.refresh();
    check(result.status == ObservationStatus::OK && result.state, "Reader must continue to refresh");
    check(result.state->weapon.rounds == expectedRounds - 1,
          "Observed state must reflect the second consumed round");
    check(result.state->metadata.sequence == 2 && result.state->metadata.observedAt >= first.observedAt,
          "Observations must advance the sequence and preserve monotonic time");

    // Clearing the simulation address must surface as simulation-unbound.
    g_testAnchor.worldAddress = 0;
    result = reader.refresh();
    check(result.status == ObservationStatus::STATE_NOT_FOUND && !result.state,
          "Cleared anchor must be reported as simulation-unbound");
    game.update(result.state);
    check(!game.state() && game.freshnessAt() == OBSERVATION_FRESHNESS::UNAVAILABLE,
          "A failed acquisition must clear the previous game observation");
    g_testAnchor.worldAddress = reinterpret_cast<std::uintptr_t>(&world);

    reader.detach();
    check(!reader.attached(), "Detach must release the reader");
    check(!reader.refresh().state, "Detached reader must not retain an observation");
    check(reader.attach(currentPid(), currentExecutable()), "Reader can attach again");
    const auto restarted = reader.refresh();
    check(restarted.state && restarted.state->metadata.sequence == 1,
          "A new attachment starts a fresh sequence");
    check(!reader.connect(0, {}) && !reader.attached() && !reader.refresh().state,
          "An invalid replacement target must clear the previous attachment");
    return 0;
}
