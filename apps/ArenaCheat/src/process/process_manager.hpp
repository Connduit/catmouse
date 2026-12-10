#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace Arena::Cheat
{

enum class TARGET_STATUS
{
    NOT_RUNNING,
    DETECTED,
    SCAN_UNAVAILABLE
};

struct TargetProcess
{
    TARGET_STATUS status{TARGET_STATUS::NOT_RUNNING};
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

} // namespace Arena::Cheat
