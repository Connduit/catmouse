#include "anti_cheat_status.hpp"
#include "integrity.hpp"
#include "scoring.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace fs = std::filesystem;

void expect(bool condition, std::string_view description)
{
    if (!condition)
    {
        std::cerr << description << '\n';
        std::exit(1);
    }
}

int main()
{
    Arena::anticheat::EvidenceScorer scorer;
    scorer.observeBehaviorWindow(true, "Suspicious aim window");
    expect(scorer.current().score == 15 && scorer.current().confidence == 55,
           "Behavior evidence scoring");
    scorer.observe(Arena::anticheat::EVIDENCE_KIND::RUNTIME, "Executable memory changed");
    expect(scorer.current().score == 75 && scorer.current().integrityFailures == 1 &&
               scorer.current().confidence == 95,
           "Independent integrity evidence scoring");
    scorer.observeCleanWindow();
    expect(scorer.current().score == 73, "Clean windows reduce accumulated suspicion");

    const auto directory = fs::path("integrity-fixture");
    fs::create_directories(directory);
    const auto game = directory / "ArenaGame.fixture";
    const auto manifest = directory / "ArenaGame.sha256";
    const auto status = directory / Arena::antiCheatStatusFile;

    std::ofstream(game, std::ios::binary).close();
    expect(Arena::sha256File(game) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
           "SHA-256 empty vector failed");
    std::ofstream(game, std::ios::binary) << "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    expect(Arena::sha256File(game) == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1",
           "SHA-256 multi-block padding vector failed");
    std::ofstream(game, std::ios::binary) << "abc";
    constexpr auto digest = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    expect(Arena::sha256File(game) == digest, "SHA-256 abc vector failed");

    using enum Arena::INTEGRITY;
    std::ofstream(manifest) << "broken\n";
    expect(Arena::verifyExecutable(game) == MANIFEST_UNAVAILABLE, "Invalid manifest must be unavailable");
    std::ofstream(manifest) << digest << '\n';
    expect(Arena::verifyExecutable(game) == VERIFIED, "Original executable must match");
    std::ofstream(game, std::ios::binary | std::ios::app) << 'd';
    expect(Arena::verifyExecutable(game) == MISMATCH, "Modified executable must mismatch");
    fs::remove(game);
    expect(Arena::verifyExecutable(game) == EXECUTABLE_UNAVAILABLE, "Missing executable must be unavailable");

    using enum Arena::ANTI_CHEAT_STATUS;
    std::ofstream(status) << "arena-status-v1 monitoring " << Arena::unixMilliseconds() << '\n';
    expect(Arena::readAntiCheatStatus(status) == MONITORING, "Fresh heartbeat must be active");
    std::ofstream(status) << "arena-status-v1 monitoring " << Arena::unixMilliseconds() - 6000 << '\n';
    expect(Arena::readAntiCheatStatus(status) == UNAVAILABLE, "Stale heartbeat must be unavailable");
    std::ofstream(status) << "arena-status-v1 stopped " << Arena::unixMilliseconds() << '\n';
    expect(Arena::readAntiCheatStatus(status) == STOPPED, "Intentional stop must remain distinguishable");
    fs::remove(status);
    fs::remove(manifest);
    fs::remove(directory);
}
