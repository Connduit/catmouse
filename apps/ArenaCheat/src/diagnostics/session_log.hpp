#pragma once

#include "process/process_manager.hpp"
#include "game/arena_game_snapshot.hpp"

#include <fstream>
#include <optional>
#include <tuple>

namespace Arena::Cheat
{

class SessionLog
{
public:
    explicit SessionLog(const std::filesystem::path& directory);

    void observe(TARGET_STATUS status, std::uint32_t pid, SnapshotStatus memory);
    void featureChanged(const char* feature, bool enabled);

private:
    std::ostream& output();

    std::ofstream file_;
    std::optional<std::tuple<TARGET_STATUS, std::uint32_t, SnapshotStatus>> previous_;
};

} // namespace Arena::Cheat
