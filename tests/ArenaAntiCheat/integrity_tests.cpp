#include "anti_cheat_status.hpp"
#include "integrity.hpp"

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
    const auto directory = fs::path("integrity-fixture");
    fs::create_directories(directory);
    const auto game = directory / "ArenaLab.fixture";
    const auto manifest = directory / "ArenaLab.sha256";
    const auto status = directory / arena::antiCheatStatusFile;

    std::ofstream(game, std::ios::binary).close();
    expect(arena::sha256File(game) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
           "SHA-256 empty vector failed");
    std::ofstream(game, std::ios::binary) << "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    expect(arena::sha256File(game) == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1",
           "SHA-256 multi-block padding vector failed");
    std::ofstream(game, std::ios::binary) << "abc";
    constexpr auto digest = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    expect(arena::sha256File(game) == digest, "SHA-256 abc vector failed");

    using enum arena::Integrity;
    std::ofstream(manifest) << "broken\n";
    expect(arena::verifyExecutable(game) == manifestUnavailable, "Invalid manifest must be unavailable");
    std::ofstream(manifest) << digest << '\n';
    expect(arena::verifyExecutable(game) == verified, "Original executable must match");
    std::ofstream(game, std::ios::binary | std::ios::app) << 'd';
    expect(arena::verifyExecutable(game) == mismatch, "Modified executable must mismatch");
    fs::remove(game);
    expect(arena::verifyExecutable(game) == executableUnavailable, "Missing executable must be unavailable");

    using enum arena::AntiCheatStatus;
    std::ofstream(status) << "arena-status-v1 monitoring " << arena::unixMilliseconds() << '\n';
    expect(arena::readAntiCheatStatus(status) == monitoring, "Fresh heartbeat must be active");
    std::ofstream(status) << "arena-status-v1 monitoring " << arena::unixMilliseconds() - 6000 << '\n';
    expect(arena::readAntiCheatStatus(status) == unavailable, "Stale heartbeat must be unavailable");
    std::ofstream(status) << "arena-status-v1 stopped " << arena::unixMilliseconds() << '\n';
    expect(arena::readAntiCheatStatus(status) == stopped, "Intentional stop must remain distinguishable");
    fs::remove(status);
    fs::remove(manifest);
    fs::remove(directory);
}
