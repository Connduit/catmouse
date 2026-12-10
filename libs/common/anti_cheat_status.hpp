#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

namespace Arena
{

enum class ANTI_CHEAT_STATUS
{
    UNAVAILABLE,
    MONITORING,
    STOPPED
};

inline constexpr auto antiCheatStatusFile = "ArenaAntiCheat.status";

inline auto unixMilliseconds()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

inline ANTI_CHEAT_STATUS readAntiCheatStatus(const std::filesystem::path& path)
{
    std::ifstream input(path);
    std::string version, state;
    decltype(unixMilliseconds()) timestamp{};
    if (!(input >> version >> state >> timestamp) || version != "arena-status-v1")
    {
        return ANTI_CHEAT_STATUS::UNAVAILABLE;
    }
    if (state == "stopped")
    {
        return ANTI_CHEAT_STATUS::STOPPED;
    }
    const auto now = unixMilliseconds();
    if (state == "monitoring" && timestamp <= now && timestamp >= now - 5000)
    {
        return ANTI_CHEAT_STATUS::MONITORING;
    }
    return ANTI_CHEAT_STATUS::UNAVAILABLE;
}

} // namespace Arena
