#pragma once

#include "anti_cheat_status.hpp"

#include <cstdint>
#include <optional>

namespace arena {

struct GameplayTelemetry {
    long long timestamp{};
    int health{}, rounds{}, reserve{};
    int expectedHealth{}, expectedRounds{}, expectedReserve{};
    int maxHealth{}, maxRounds{}, maxReserve{};
    unsigned heartbeatLosses{};
    bool heartbeatSeen{};
};

inline auto telemetryPath(const std::filesystem::path& directory, std::uint32_t pid) {
    return directory / ("ArenaLab." + std::to_string(pid) + ".telemetry");
}

inline bool freshTelemetry(long long timestamp, long long now) {
    return timestamp >= now - 2500 && timestamp <= now;
}

inline std::optional<GameplayTelemetry> readTelemetry(const std::filesystem::path& path) {
    std::ifstream input(path);
    std::string version;
    GameplayTelemetry t;
    if (!(input >> version >> t.timestamp >> t.health >> t.rounds >> t.reserve
          >> t.expectedHealth >> t.expectedRounds >> t.expectedReserve
          >> t.maxHealth >> t.maxRounds >> t.maxReserve
          >> t.heartbeatLosses >> t.heartbeatSeen) ||
        version != "arena-telemetry-v1" || !freshTelemetry(t.timestamp, unixMilliseconds()) ||
        t.maxHealth <= 0 || t.maxRounds <= 0 || t.maxReserve < 0) {
        return std::nullopt;
    }
    return t;
}

inline bool publishTelemetry(const std::filesystem::path& path, const GameplayTelemetry& t) {
    auto temporary = path;
    temporary += ".tmp";
    std::ofstream output(temporary, std::ios::trunc);
    output << "arena-telemetry-v1 " << t.timestamp << ' ' << t.health << ' '
           << t.rounds << ' ' << t.reserve << ' ' << t.expectedHealth << ' '
           << t.expectedRounds << ' ' << t.expectedReserve << ' ' << t.maxHealth << ' '
           << t.maxRounds << ' ' << t.maxReserve << ' ' << t.heartbeatLosses << ' '
           << t.heartbeatSeen << '\n';
    output.close();
    std::error_code error;
    if (output) {
        std::filesystem::rename(temporary, path, error);
    }
    return output && !error;
}

} // namespace arena
