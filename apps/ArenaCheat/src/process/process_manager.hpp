#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace arena::cheat
{

enum class TargetStatus
{
    notRunning,
    detected,
    scanUnavailable
};

struct TargetProcess
{
    TargetStatus status{TargetStatus::notRunning};
    std::uint32_t pid{};
    std::filesystem::path executable;
};

class ProcessManager
{
public:
    explicit ProcessManager(std::filesystem::path applicationDirectory);
    TargetProcess scan() const;

private:
    bool isExpectedExecutable(const std::filesystem::path& path) const;
    std::vector<std::filesystem::path> expectedPaths_;
};

} // namespace arena::cheat
