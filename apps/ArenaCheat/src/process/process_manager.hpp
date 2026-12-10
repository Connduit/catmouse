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

struct ModuleRange
{
    std::uintptr_t start{};
    std::uintptr_t end{};
};

class ProcessManager
{
public:
    ProcessManager() = default;
    ProcessManager(std::filesystem::path applicationDirectory, std::filesystem::path executable);
    ~ProcessManager();
    ProcessManager(const ProcessManager&) = delete;
    ProcessManager& operator=(const ProcessManager&) = delete;

    bool attach(std::uint32_t pid, const std::filesystem::path& executablePath);
    void detach();
    bool matches(std::uint32_t pid, const std::filesystem::path& executablePath) const;
    bool attached() const;
    bool writable() const;
    std::vector<ModuleRange> moduleRanges() const;
    TargetProcess scan() const;

private:
    friend class Memory;

    void* handle_{};
    std::uint32_t pid_{};
    std::filesystem::path executablePath_;
    bool writable_{};
    std::filesystem::path executable_;
    bool isExpectedExecutable(const std::filesystem::path& path) const;
    std::vector<std::filesystem::path> expectedPaths_;
};

} // namespace Arena::Cheat
