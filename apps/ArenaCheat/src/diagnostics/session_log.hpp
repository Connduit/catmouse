#pragma once

#include "backend/snapshot/memory_read_result.hpp"
#include "target/arena_lab_target.hpp"

#include <fstream>
#include <optional>
#include <tuple>

namespace arena::cheat {

class SessionLog {
public:
    explicit SessionLog(const std::filesystem::path& directory);

    void observe(TargetStatus status, std::uint32_t pid, MemoryReadStatus memory);
    void featureChanged(const char* feature, bool enabled);

private:
    std::ostream& output();

    std::ofstream file_;
    std::optional<std::tuple<TargetStatus, std::uint32_t, MemoryReadStatus>> previous_;
};

} // namespace arena::cheat
