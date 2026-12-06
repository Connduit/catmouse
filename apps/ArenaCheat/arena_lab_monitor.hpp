#pragma once

#include "arena_lab_memory_reader.hpp"

#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <vector>

namespace arena {

enum class TargetStatus { notRunning, detected, scanUnavailable };

struct TargetObservation {
    TargetStatus status{TargetStatus::notRunning};
    std::uint32_t pid{};
    MemoryReadResult memory{};

    bool operator==(const TargetObservation&) const = default;
};

class ArenaLabMonitor {
public:
    ArenaLabMonitor(std::filesystem::path applicationDirectory, std::ostream& log);
    TargetObservation refresh();

private:
    TargetObservation scan();
    bool isExpectedExecutable(const std::filesystem::path& path) const;

    std::vector<std::filesystem::path> expectedPaths_;
    std::ostream& log_;
    TargetObservation previous_{};
    bool hasObservation_{};
    ArenaLabMemoryReader reader_;
    std::uint32_t attachedPid_{};
    std::filesystem::path attachedExecutable_;
};

} // namespace arena
