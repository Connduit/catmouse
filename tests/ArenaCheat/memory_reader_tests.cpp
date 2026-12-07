#include "backend/memory/arena_lab_memory_reader.hpp"
#include "introspect.hpp"
#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string_view>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

using namespace arena;

// The reader scans the target executable module for the anchor. For the test we
// declare the anchor as a global in this test binary and scan the current
// process so the cross-process read path is exercised against itself.
volatile ArenaLabStateAnchor g_testAnchor{
    .versionField = arenaLabStateVersion,
};

std::filesystem::path currentExecutable() {
#ifdef _WIN32
    wchar_t path[32768] = {};
    GetModuleFileNameW(nullptr, path, 32768);
    return std::filesystem::path(path);
#else
    return std::filesystem::read_symlink("/proc/self/exe");
#endif
}

std::uint32_t currentPid() {
#ifdef _WIN32
    return GetCurrentProcessId();
#else
    return static_cast<std::uint32_t>(getpid());
#endif
}

} // namespace

int main() {
    const ArenaLabSnapshot empty;
    check(empty.player.health == 0 && empty.weapon.rounds == 0 && empty.bots.total == 0 &&
              empty.metadata.freshnessAt(SnapshotMetadata::Clock::now()) == ObservationFreshness::unavailable,
          "Default snapshot is unavailable");
    const MemoryReadResult uninitialized;
    check(!uninitialized.snapshot && uninitialized.freshnessAt() == ObservationFreshness::unavailable,
          "Default read result must not contain a snapshot");

    Simulation simulation;
    for (std::size_t i = 0; i < sizeof(arenaLabStateMagic); ++i) {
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

    ArenaLabMemoryReader reader;
    check(reader.attach(currentPid(), currentExecutable()),
          "Self-attach must succeed for the memory reader test");

    MemoryReadResult result = reader.refresh();
    check(result.status == MemoryReadStatus::ok && result.snapshot,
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
    check(first.sequence == 1 && result.freshnessAt(first.observedAt) == ObservationFreshness::valid &&
              result.freshnessAt(first.observedAt + std::chrono::seconds(1)) == ObservationFreshness::stale,
          "A successful read starts fresh and ages into stale");
    check(result.freshnessAt(first.observedAt - std::chrono::milliseconds(1)) ==
              ObservationFreshness::unavailable, "A time before capture cannot be fresh");

    // Let the weapon cooldown expire before firing a second shot.
    while (simulation.weapon().cooldown > 0.0f) {
        simulation.tick({});
    }
    simulation.tick({.fire = true});
    result = reader.refresh();
    check(result.status == MemoryReadStatus::ok && result.snapshot, "Reader must continue to refresh");
    check(result.snapshot->weapon.rounds == expectedRounds - 1,
          "Snapshot must reflect the second consumed round");
    check(result.snapshot->metadata.sequence == 2 && result.snapshot->metadata.observedAt >= first.observedAt,
          "Snapshots must advance the sequence and preserve monotonic time");

    // Clearing the simulation address must surface as simulation-unbound.
    g_testAnchor.simulationAddress = 0;
    result = reader.refresh();
    check(result.status == MemoryReadStatus::simulationUnbound && !result.snapshot &&
              result.freshnessAt() == ObservationFreshness::unavailable,
          "Cleared anchor must be reported as simulation-unbound");
    g_testAnchor.simulationAddress = reinterpret_cast<std::uintptr_t>(&simulation);

    reader.detach();
    check(!reader.attached(), "Detach must release the reader");
    check(!reader.refresh().snapshot, "Detached reader must not retain an observation");
    check(reader.attach(currentPid(), currentExecutable()), "Reader can attach again");
    const auto restarted = reader.refresh();
    check(restarted.snapshot && restarted.snapshot->metadata.sequence == 1,
          "A new attachment starts a fresh sequence");
    return 0;
}
