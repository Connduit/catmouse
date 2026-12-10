#include "game/game.hpp"
#include "introspect.hpp"
#include "memory/memory.hpp"
#include "simulation.hpp"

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
volatile ArenaLabStateAnchor g_testAnchor{
    .versionField = arenaLabStateVersion,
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
    const ArenaLabSnapshot empty;
    check(empty.player.health == 0 && empty.weapon.rounds == 0 && empty.bots.total == 0 &&
              empty.metadata.freshnessAt(SnapshotMetadata::Clock::now()) == OBSERVATION_FRESHNESS::UNAVAILABLE,
          "Default snapshot is unavailable");
    const MemoryReadResult uninitialized;
    check(uninitialized.status == MEMORY_READ_STATUS::NOT_ATTACHED && !uninitialized.snapshot,
          "Default read result must report a disconnected reader");
    Arena::Cheat::Game game;
    check(game.freshnessAt() == OBSERVATION_FRESHNESS::UNAVAILABLE,
          "Game must start without a current observation");

    Simulation simulation;
    for (std::size_t i = 0; i < sizeof(arenaLabStateMagic); ++i)
    {
        g_testAnchor.tag[i] = arenaLabStateMagic[i];
    }
    g_testAnchor.simulationAddress = reinterpret_cast<std::uintptr_t>(&simulation);

    // Move and fire so the snapshot has non-default values to verify.
    simulation.tick({.forward = 1, .sprint = true});
    simulation.tick({.fire = true});
    const int expectedHealth = simulation.player().life.health;
    const int expectedRounds = simulation.weapon().rounds;
    const int expectedReserve = simulation.weapon().reserve;
    const float expectedZ = simulation.player().position.z;
    check(expectedRounds == Weapon::capacity - 1, "Baseline shot must consume one round");

    Memory reader;
    check(reader.attach(currentPid(), currentExecutable()),
          "Self-attach must succeed for the memory reader test");

    MemoryReadResult result = reader.refresh();
    check(result.status == MEMORY_READ_STATUS::OK && result.snapshot,
          "Reader must produce a snapshot of the current process");
    check(result.snapshot->player.health == expectedHealth,
          "Snapshot health must match the live simulation");
    check(result.snapshot->weapon.rounds == expectedRounds,
          "Snapshot rounds must match the live simulation");
    check(result.snapshot->weapon.reserve == expectedReserve,
          "Snapshot reserve must match the live simulation");
    check(result.snapshot->bots.total == 4, "Snapshot must report four bots");
    check(std::abs(result.snapshot->player.position.z - expectedZ) < 0.001f,
          "Snapshot position must match the live simulation");

    const auto first = result.snapshot->metadata;
    game.update(result.snapshot);
    check(first.sequence == 1 && game.freshnessAt(first.observedAt) == OBSERVATION_FRESHNESS::VALID &&
              game.freshnessAt(first.observedAt + std::chrono::seconds(1)) == OBSERVATION_FRESHNESS::STALE,
          "A successful read starts fresh and ages into stale");
    check(game.freshnessAt(first.observedAt - std::chrono::milliseconds(1)) ==
              OBSERVATION_FRESHNESS::UNAVAILABLE,
          "A time before capture cannot be fresh");

    // Let the weapon cooldown expire before firing a second shot.
    while (simulation.weapon().cooldown > 0.0f)
    {
        simulation.tick({});
    }
    simulation.tick({.fire = true});
    check(reader.connect(currentPid(), currentExecutable()),
          "Connecting to the same process must reuse the attachment");
    result = reader.refresh();
    check(result.status == MEMORY_READ_STATUS::OK && result.snapshot, "Reader must continue to refresh");
    check(result.snapshot->weapon.rounds == expectedRounds - 1,
          "Snapshot must reflect the second consumed round");
    check(result.snapshot->metadata.sequence == 2 && result.snapshot->metadata.observedAt >= first.observedAt,
          "Snapshots must advance the sequence and preserve monotonic time");

    // Clearing the simulation address must surface as simulation-unbound.
    g_testAnchor.simulationAddress = 0;
    result = reader.refresh();
    check(result.status == MEMORY_READ_STATUS::SIMULATION_UNBOUND && !result.snapshot,
          "Cleared anchor must be reported as simulation-unbound");
    game.update(result.snapshot);
    check(!game.snapshot() && game.freshnessAt() == OBSERVATION_FRESHNESS::UNAVAILABLE,
          "A failed acquisition must clear the previous game observation");
    g_testAnchor.simulationAddress = reinterpret_cast<std::uintptr_t>(&simulation);

    reader.detach();
    check(!reader.attached(), "Detach must release the reader");
    check(!reader.refresh().snapshot, "Detached reader must not retain an observation");
    check(reader.attach(currentPid(), currentExecutable()), "Reader can attach again");
    const auto restarted = reader.refresh();
    check(restarted.snapshot && restarted.snapshot->metadata.sequence == 1,
          "A new attachment starts a fresh sequence");
    check(!reader.connect(0, {}) && !reader.attached() && !reader.refresh().snapshot,
          "An invalid replacement target must clear the previous attachment");
    return 0;
}
