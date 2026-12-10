#pragma once

#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <vector>

namespace arena
{

enum class TargetStatus
{
    notRunning,
    detected,
    scanUnavailable
};

struct TargetObservation
{
    TargetStatus status{TargetStatus::notRunning};
    std::uint32_t pid{};
    std::filesystem::path executable;

    bool operator==(const TargetObservation&) const = default;
};

class ArenaLabMonitor
{
public:
    ArenaLabMonitor(std::filesystem::path applicationDirectory, std::ostream& log);
    TargetObservation refresh();
    TargetObservation observe() const;

private:
    bool isExpectedExecutable(const std::filesystem::path& path) const;

    std::vector<std::filesystem::path> expectedPaths_;
    std::ostream& log_;
    TargetObservation previous_{};
    bool hasObservation_{};
};

} // namespace arena
