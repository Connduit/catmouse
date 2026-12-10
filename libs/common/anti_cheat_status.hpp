#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

namespace arena
{

enum class AntiCheatStatus
{
    unavailable,
    monitoring,
    stopped
};

inline constexpr auto antiCheatStatusFile = "ArenaAntiCheat.status";

inline auto unixMilliseconds()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

inline AntiCheatStatus readAntiCheatStatus(const std::filesystem::path& path)
{
    std::ifstream input(path);
    std::string version, state;
    decltype(unixMilliseconds()) timestamp{};
    if (!(input >> version >> state >> timestamp) || version != "arena-status-v1")
    {
        return AntiCheatStatus::unavailable;
    }
    if (state == "stopped")
    {
        return AntiCheatStatus::stopped;
    }
    const auto now = unixMilliseconds();
    if (state == "monitoring" && timestamp <= now && timestamp >= now - 5000)
    {
        return AntiCheatStatus::monitoring;
    }
    return AntiCheatStatus::unavailable;
}

} // namespace arena
