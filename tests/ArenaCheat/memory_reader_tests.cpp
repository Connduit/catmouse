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
    check(result.status == MemoryReadStatus::ok,
          "Reader must produce a snapshot of the current process");
    check(result.snapshot.playerHealth == expectedHealth,
          "Snapshot health must match the live simulation");
    check(result.snapshot.weaponRounds == expectedRounds,
          "Snapshot rounds must match the live simulation");
    check(result.snapshot.weaponReserve == expectedReserve,
          "Snapshot reserve must match the live simulation");
    check(result.snapshot.botsTotal == 4, "Snapshot must report four bots");
    check(std::abs(result.snapshot.playerPosition.z - expectedZ) < 0.001f,
          "Snapshot position must match the live simulation");

    // Let the weapon cooldown expire before firing a second shot.
    while (simulation.weapon().cooldown > 0.0f) {
        simulation.tick({});
    }
    simulation.tick({.fire = true});
    result = reader.refresh();
    check(result.status == MemoryReadStatus::ok, "Reader must continue to refresh");
    check(result.snapshot.weaponRounds == expectedRounds - 1,
          "Snapshot must reflect the second consumed round");

    // Clearing the simulation address must surface as simulation-unbound.
    g_testAnchor.simulationAddress = 0;
    result = reader.refresh();
    check(result.status == MemoryReadStatus::simulationUnbound,
          "Cleared anchor must be reported as simulation-unbound");
    g_testAnchor.simulationAddress = reinterpret_cast<std::uintptr_t>(&simulation);

    reader.detach();
    check(!reader.attached(), "Detach must release the reader");
    return 0;
}
