#pragma once

#include "anti_cheat_status.hpp"
#include "telemetry_file.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace Arena
{

struct GameplayTelemetry
{
    long long timestamp{};
    int health{}, rounds{}, reserve{};
    int expectedHealth{}, expectedRounds{}, expectedReserve{};
    int maxHealth{}, maxRounds{}, maxReserve{};
    unsigned heartbeatLosses{};
    bool heartbeatSeen{};
};

inline auto telemetryPath(const std::filesystem::path& directory, std::uint32_t pid)
{
    return directory / ("ArenaGame." + std::to_string(pid) + ".telemetry");
}

inline bool freshTelemetry(long long timestamp, long long now)
{
    return timestamp >= now - 2500 && timestamp <= now;
}

inline std::optional<GameplayTelemetry> readTelemetry(const std::filesystem::path& path)
{
    std::ifstream input(path);
    std::string version;
    GameplayTelemetry t;
    int heartbeatSeen{};
    std::string extra;
    if (!(input >> version >> t.timestamp >> t.health >> t.rounds >> t.reserve >> t.expectedHealth >> t.expectedRounds >> t.expectedReserve >> t.maxHealth >> t.maxRounds >> t.maxReserve >> t.heartbeatLosses >> heartbeatSeen) ||
        version != "arena-telemetry-v1" || !freshTelemetry(t.timestamp, unixMilliseconds()) ||
        t.maxHealth <= 0 || t.maxRounds <= 0 || t.maxReserve < 0 ||
        (heartbeatSeen != 0 && heartbeatSeen != 1) || (input >> extra))
    {
        return std::nullopt;
    }
    t.heartbeatSeen = heartbeatSeen != 0;
    return t;
}

inline bool publishTelemetry(const std::filesystem::path& path, const GameplayTelemetry& t)
{
    auto temporary = path;
    temporary += ".tmp";
    std::ofstream output(temporary, std::ios::trunc);
    output << "arena-telemetry-v1 " << t.timestamp << ' ' << t.health << ' '
           << t.rounds << ' ' << t.reserve << ' ' << t.expectedHealth << ' '
           << t.expectedRounds << ' ' << t.expectedReserve << ' ' << t.maxHealth << ' '
           << t.maxRounds << ' ' << t.maxReserve << ' ' << t.heartbeatLosses << ' '
           << t.heartbeatSeen << '\n';
    output.close();
    return output && replaceTelemetryFile(temporary, path);
}

} // namespace Arena
