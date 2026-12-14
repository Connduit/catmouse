#include "runtime_checks.hpp"
#include "arena_world.hpp"

#include <cstdlib>
#include <iostream>

#include <process.h>

namespace
{
using namespace Arena;
using enum CHECK_STATE;

void expect(bool ok, const char* message)
{
    if (!ok)
    {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

GameplayTelemetry report(const ArenaWorld& game)
{
    const auto& ledger = game.gameplayLedger();
    return {unixMilliseconds(), game.player().life.health, game.weapon().rounds,
            game.weapon().reserve, ledger.health, ledger.rounds, ledger.reserve,
            Vitality{}.health, Weapon::capacity, Weapon{}.reserve};
}
}

int main(int, char** argv)
{
    RuntimeCheck runtime;
    CodeSnapshot code{{0x1000, {std::byte{1}, std::byte{2}}}};
    expect(runtime.inspect(std::nullopt).state == UNAVAILABLE, "Denied memory access");
    expect(runtime.inspect(code).state == BASELINE, "First runtime sample");
    expect(runtime.inspect(code).state == NORMAL, "Unchanged code");
    code.front().second.front() = std::byte{3};
    expect(runtime.inspect(code).state == SUSPICIOUS, "Modified mapped code");
    code.front().second.front() = std::byte{1};
    code.front().first = 0x2000;
    expect(runtime.inspect(code).state == SUSPICIOUS, "Unexpected executable remap");
    expect(RuntimeCheck{}.inspect(code).state == BASELINE, "A restart gets its own baseline");

    ModuleCheck modules;
    expect(modules.inspect(std::nullopt, {}).finding.state == UNAVAILABLE, "Module access denied");
    const std::filesystem::path gameImage{"C:/game/ArenaGame.exe"};
    const std::filesystem::path overlay{"C:/game/startup-overlay.dll"};
    const std::filesystem::path driver{"C:/Windows/System32/driver.dll"};
    const ModuleSet trusted{"C:/Windows/System32"};
    expect(modules.inspect(ModuleSet{gameImage, overlay}, trusted)
                   .finding.state == BASELINE,
           "Initial module baseline");
    const auto legitimate = modules.inspect(ModuleSet{gameImage, driver}, trusted);
    expect(legitimate.finding.state == NORMAL && legitimate.loaded.contains(driver) && legitimate.unloaded.contains(overlay),
           "Known system roots and module transitions");
    expect(modules.inspect(ModuleSet{gameImage, "C:/Windows/System32-other/unknown.dll"}, trusted)
                   .finding.state == SUSPICIOUS,
           "Lookalike system root");

    ArenaWorld game;
    bool sawDamage = false, sawShot = false, sawReload = false, sawRespawn = false;
    auto previous = report(game);
    for (int i = 0; i < 6000; ++i)
    {
        game.tick({.forward = i % 1200 < 200 ? 1.0f : 0.0f, .fire = i % 1200 < 250});
        const auto current = report(game);
        expect(current.health == current.expectedHealth && current.rounds == current.expectedRounds &&
                   current.reserve == current.expectedReserve,
               "Ordinary tick and ledger disagree");
        expect(checkHealth(current).state == NORMAL && checkAmmo(current).state == NORMAL,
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
    expect(checkHealth(sample).state == SUSPICIOUS, "Health bounds");
    sample.expectedHealth = 50;
    sample.health = 100;
    expect(checkHealth(sample).state == SUSPICIOUS, "Unexplained health restoration");
    sample.expectedRounds = 3;
    sample.rounds = 12;
    expect(checkAmmo(sample).state == SUSPICIOUS, "Unexplained magazine restoration");
    sample.rounds = 3;
    sample.reserve = -1;
    expect(checkAmmo(sample).state == SUSPICIOUS, "Reserve bounds");
    sample.reserve = 50;
    sample.expectedReserve = 49;
    expect(checkAmmo(sample).state == SUSPICIOUS, "Unexplained reserve restoration");
    expect(checkHeartbeat(sample).state == UNAVAILABLE, "Heartbeat not yet observed");
    sample.heartbeatSeen = true;
    expect(checkHeartbeat(sample).state == NORMAL, "Heartbeat observed");
    ++sample.heartbeatLosses;
    expect(checkHeartbeat(sample).state == SUSPICIOUS, "Game observed heartbeat loss");
    expect(checkTelemetryContinuity(sample, std::nullopt).state == BASELINE,
           "First gameplay telemetry timestamp");
    expect(checkTelemetryContinuity(sample, sample.timestamp - 1).state == NORMAL,
           "Advancing gameplay telemetry timestamp");
    expect(checkTelemetryContinuity(sample, sample.timestamp).state == SUSPICIOUS,
           "Repeated gameplay telemetry timestamp");
    expect(!freshTelemetry(1000, 4000) && !freshTelemetry(5000, 4000), "Stale and future telemetry");
    const std::filesystem::path path = "runtime-check-test.telemetry";
    sample.timestamp = unixMilliseconds();
    expect(publishTelemetry(path, sample), "Publish telemetry");
    const auto published = readTelemetry(path);
    expect(published && published->health == sample.health, "Telemetry round trip");
    expect(publishTelemetry(path, sample), "Replace published telemetry atomically");
    std::filesystem::remove(path);

    const auto pid = _getpid();
    const auto self = std::filesystem::canonical(argv[0]);
    const auto snapshot = sampleProcess(pid, self, true, true);
    expect(snapshot.modules && !snapshot.modules->empty(), "Enumerate real self modules");
    expect(snapshot.code && !snapshot.code->empty(), "Read real self code pages");
}
