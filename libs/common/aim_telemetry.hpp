#pragma once

#include "gameplay_telemetry.hpp"
#include "math.hpp"

#include <array>
#include <cmath>
#include <deque>
#include <iomanip>
#include <limits>
#include <locale>
#include <vector>

namespace Arena
{

struct AimTarget
{
    Vec3 position;
    bool visible{};
};

struct AimFrame
{
    std::uint64_t sequence{};
    double time{}, frameTime{};
    Vec3 position;
    float eyeHeight{}, yaw{}, pitch{}, roll{}, mouseX{}, mouseY{};
    unsigned shots{}, hits{};
    bool continuous{};
    std::array<AimTarget, 4> enemies{};
};

inline constexpr std::size_t aimHistoryLimit = 384;

inline auto aimTelemetryPath(const std::filesystem::path& directory, std::uint32_t pid)
{
    return directory / ("ArenaGame." + std::to_string(pid) + ".aim");
}

inline bool publishAimFrames(const std::filesystem::path& path, const std::deque<AimFrame>& frames)
{
    auto temporary = path;
    temporary += ".tmp";
    std::ofstream out(temporary);
    out.imbue(std::locale::classic());
    out << "arena-aim-v2 " << unixMilliseconds() << ' ' << frames.size() << '\n'
        << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (const auto& f : frames)
    {
        out << f.sequence << ' ' << f.time << ' ' << f.frameTime << ' '
            << f.position.x << ' ' << f.position.y << ' ' << f.position.z << ' '
            << f.eyeHeight << ' ' << f.yaw << ' ' << f.pitch << ' ' << f.roll << ' ' << f.mouseX << ' ' << f.mouseY << ' '
            << f.shots << ' ' << f.hits << ' ' << f.continuous;
        for (const auto& enemy : f.enemies)
        {
            out << ' ' << enemy.position.x << ' ' << enemy.position.y << ' '
                << enemy.position.z << ' ' << enemy.visible;
        }
        out << '\n';
    }
    out.close();
    return out && replaceTelemetryFile(temporary, path);
}

inline bool validAimFrame(const AimFrame& frame)
{
    const auto valid = [](Vec3 v)
    {
        return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) &&
               std::abs(v.x) < 10000 && std::abs(v.y) < 10000 && std::abs(v.z) < 10000;
    };
    return frame.sequence > 0 && std::isfinite(frame.time) && frame.time >= 0 &&
           frame.frameTime > 0 && std::isfinite(frame.frameTime) &&
           valid(frame.position) && std::abs(frame.eyeHeight) <= 10 && std::abs(frame.yaw) <= 3.142f &&
           std::abs(frame.pitch) <= 1.571f && std::abs(frame.roll) <= 3.142f &&
           std::isfinite(frame.mouseX) && std::isfinite(frame.mouseY) && frame.hits <= frame.shots && frame.shots <= 16 &&
           std::ranges::all_of(frame.enemies, [&](const auto& enemy)
                               {
                                   return valid(enemy.position);
                               });
}

inline std::optional<std::vector<AimFrame>> readAimFrames(const std::filesystem::path& path)
{
    std::error_code error;
    if (std::filesystem::file_size(path, error) > 256 * 1024 || error)
    {
        return std::nullopt;
    }
    std::ifstream in(path);
    in.imbue(std::locale::classic());
    std::string version;
    long long published{};
    std::size_t count{};
    if (!(in >> version >> published >> count) || (version != "arena-aim-v1" && version != "arena-aim-v2") ||
        !freshTelemetry(published, unixMilliseconds()) || count == 0 || count > aimHistoryLimit)
    {
        return std::nullopt;
    }
    std::vector<AimFrame> frames(count);
    for (auto& f : frames)
    {
        if (!(in >> f.sequence >> f.time >> f.frameTime >> f.position.x >> f.position.y >>
              f.position.z >> f.eyeHeight >> f.yaw >> f.pitch) ||
            (version == "arena-aim-v2" && !(in >> f.roll)) ||
            !(in >> f.mouseX >> f.mouseY >> f.shots >> f.hits >> f.continuous))
        {
            return std::nullopt;
        }
        for (auto& enemy : f.enemies)
        {
            if (!(in >> enemy.position.x >> enemy.position.y >> enemy.position.z >> enemy.visible))
            {
                return std::nullopt;
            }
        }
        if (!validAimFrame(f))
        {
            return std::nullopt;
        }
    }
    std::string extra;
    if (in >> extra)
    {
        return std::nullopt;
    }
    return frames;
}

} // namespace Arena
