#include "runtime_checks.hpp"
#include "simulation.hpp"

#include <cstdlib>
#include <iostream>

#ifdef _WIN32
#include <process.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

namespace {
using namespace arena;
using enum CheckState;

void expect(bool ok, const char* message) {
    if (!ok) {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

GameplayTelemetry report(const Simulation& game) {
    const auto& ledger = game.gameplayLedger();
    return {unixMilliseconds(), game.player().life.health, game.weapon().rounds,
            game.weapon().reserve, ledger.health, ledger.rounds, ledger.reserve,
            Vitality{}.health, Weapon::capacity, Weapon{}.reserve};
}
}

int main(int, char** argv) {
    RuntimeCheck runtime;
    CodeSnapshot code{{0x1000, {std::byte{1}, std::byte{2}}}};
    expect(runtime.inspect(std::nullopt).state == unavailable, "Denied memory access");
    expect(runtime.inspect(code).state == baseline, "First runtime sample");
    expect(runtime.inspect(code).state == normal, "Unchanged code");
    code.front().second.front() = std::byte{3};
    expect(runtime.inspect(code).state == suspicious, "Modified mapped code");
    code.front().second.front() = std::byte{1};
    code.front().first = 0x2000;
    expect(runtime.inspect(code).state == suspicious, "Unexpected executable remap");
    expect(RuntimeCheck{}.inspect(code).state == baseline, "A restart gets its own baseline");

    ModuleCheck modules;
    expect(modules.inspect(std::nullopt, {}).finding.state == unavailable, "Module access denied");
    const ModuleSet trusted{"/system/lib"};
    expect(modules.inspect(ModuleSet{"/game/ArenaLab", "/game/startup-overlay.so"}, trusted)
               .finding.state == baseline, "Initial module baseline");
    const auto legitimate = modules.inspect(ModuleSet{"/game/ArenaLab", "/system/lib/driver.so"},
                                            trusted);
    expect(legitimate.finding.state == normal && legitimate.loaded.contains("/system/lib/driver.so")
               && legitimate.unloaded.contains("/game/startup-overlay.so"),
           "Known system roots and module transitions");
    expect(modules.inspect(ModuleSet{"/game/ArenaLab", "/system/library/unknown.so"}, trusted)
               .finding.state == suspicious, "Lookalike system root");

    Simulation game;
    bool sawDamage = false, sawShot = false, sawReload = false, sawRespawn = false;
    auto previous = report(game);
    for (int i = 0; i < 6000; ++i) {
        game.tick({.forward = i % 1200 < 200 ? 1.0f : 0.0f, .fire = i % 1200 < 250});
        const auto current = report(game);
        expect(current.health == current.expectedHealth && current.rounds == current.expectedRounds &&
                   current.reserve == current.expectedReserve, "Ordinary tick and ledger disagree");
        expect(checkHealth(current).state == normal && checkAmmo(current).state == normal,
               "Ordinary gameplay must pass");
        sawDamage |= current.health < previous.health;
        sawShot |= current.rounds < previous.rounds;
        sawReload |= current.rounds > previous.rounds && current.reserve < previous.reserve;
        sawRespawn |= previous.health == 0 && current.health > 0;
        previous = current;
    }
    expect(sawDamage && sawShot && sawReload && sawRespawn, "Exercise all ordinary transitions");

    auto sample = report(game);
    sample.health = sample.maxHealth + 1;
    expect(checkHealth(sample).state == suspicious, "Health bounds");
    sample.expectedHealth = 50;
    sample.health = 100;
    expect(checkHealth(sample).state == suspicious, "Unexplained health restoration");
    sample.expectedRounds = 3;
    sample.rounds = 12;
    expect(checkAmmo(sample).state == suspicious, "Unexplained magazine restoration");
    sample.rounds = 3;
    sample.reserve = -1;
    expect(checkAmmo(sample).state == suspicious, "Reserve bounds");
    sample.reserve = 50;
    sample.expectedReserve = 49;
    expect(checkAmmo(sample).state == suspicious, "Unexplained reserve restoration");
    expect(checkHeartbeat(sample).state == unavailable, "Heartbeat not yet observed");
    sample.heartbeatSeen = true;
    expect(checkHeartbeat(sample).state == normal, "Heartbeat observed");
    ++sample.heartbeatLosses;
    expect(checkHeartbeat(sample).state == suspicious, "Game observed heartbeat loss");
    expect(!freshTelemetry(1000, 4000) && !freshTelemetry(5000, 4000), "Stale and future telemetry");
    const std::filesystem::path path = "runtime-check-test.telemetry";
    sample.timestamp = unixMilliseconds();
    expect(publishTelemetry(path, sample), "Publish telemetry");
    const auto published = readTelemetry(path);
    expect(published && published->health == sample.health, "Telemetry round trip");
    expect(publishTelemetry(path, sample), "Replace published telemetry atomically");
    std::filesystem::remove(path);

#if defined(_WIN32) || defined(__linux__)
#ifdef _WIN32
    const auto pid = _getpid();
#else
    const auto pid = getpid();
#endif
    const auto self = std::filesystem::canonical(argv[0]);
    const auto snapshot = sampleProcess(pid, self, true, true);
    expect(snapshot.modules && !snapshot.modules->empty(), "Enumerate real self modules");
    expect(snapshot.code && !snapshot.code->empty(), "Read real self code pages");
#endif
}
