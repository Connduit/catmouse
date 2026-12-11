#pragma once

#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <vector>

namespace Arena
{

enum class TARGET_STATUS
{
    NOT_RUNNING,
    DETECTED,
    SCAN_UNAVAILABLE
};

struct TargetObservation
{
    TARGET_STATUS status{TARGET_STATUS::NOT_RUNNING};
    std::uint32_t pid{};
    std::filesystem::path executable;

    bool operator==(const TargetObservation&) const = default;
};

class ArenaGameMonitor
{
public:
    ArenaGameMonitor(std::filesystem::path applicationDirectory, std::ostream& log);
    TargetObservation refresh();
    TargetObservation observe() const;

private:
    bool isExpectedExecutable(const std::filesystem::path& path) const;

    std::vector<std::filesystem::path> expectedPaths_;
    std::ostream& log_;
    TargetObservation previous_{};
    bool hasObservation_{};
};

} // namespace Arena
