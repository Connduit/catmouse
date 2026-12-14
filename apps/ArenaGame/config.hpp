#pragma once

#include <filesystem>

namespace Arena
{

struct ArenaConfig
{
    float mouseSensitivity{0.0025f};
    bool invertMouseY{};
    bool telemetryEnabled{true};
    bool startPaused{};
    int maxSimulationTicksPerFrame{8};

    static ArenaConfig load(const std::filesystem::path& path);
    bool save(const std::filesystem::path& path) const;
};

} // namespace Arena
