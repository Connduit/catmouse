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
};

class ArenaLabMonitor {
public:
    ArenaLabMonitor(std::filesystem::path applicationDirectory, std::ostream& log);
    TargetObservation refresh();

    void setInfiniteHealth(bool enabled);
    bool infiniteHealth() const { return infiniteHealth_; }
    void setInfiniteAmmo(bool enabled);
    bool infiniteAmmo() const { return infiniteAmmo_; }
    bool writerAttached() const;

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
    bool infiniteHealth_{};
    bool infiniteAmmo_{};
};

} // namespace arena
