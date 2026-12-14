#include "config.hpp"

#include <algorithm>
#include <exception>
#include <fstream>
#include <string>
#include <string_view>

namespace Arena
{
namespace
{

std::string trim(std::string value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
    {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

bool parseBool(std::string_view value, bool fallback)
{
    if (value == "true" || value == "1" || value == "yes")
    {
        return true;
    }
    if (value == "false" || value == "0" || value == "no")
    {
        return false;
    }
    return fallback;
}

} // namespace

ArenaConfig ArenaConfig::load(const std::filesystem::path& path)
{
    ArenaConfig config;
    std::ifstream input(path);
    std::string line;
    while (std::getline(input, line))
    {
        line = trim(line);
        if (line.empty() || line.front() == '#')
        {
            continue;
        }
        const auto separator = line.find('=');
        if (separator == std::string::npos)
        {
            continue;
        }
        const std::string key = trim(line.substr(0, separator));
        const std::string value = trim(line.substr(separator + 1));
        try
        {
            if (key == "mouse_sensitivity")
            {
                config.mouseSensitivity = std::clamp(std::stof(value), 0.0001f, 0.05f);
            }
            else if (key == "invert_mouse_y")
            {
                config.invertMouseY = parseBool(value, config.invertMouseY);
            }
            else if (key == "telemetry_enabled")
            {
                config.telemetryEnabled = parseBool(value, config.telemetryEnabled);
            }
            else if (key == "start_paused")
            {
                config.startPaused = parseBool(value, config.startPaused);
            }
            else if (key == "max_simulation_ticks")
            {
                config.maxSimulationTicksPerFrame = std::clamp(std::stoi(value), 1, 32);
            }
        }
        catch (const std::exception&)
        {
            // Ignore malformed settings and retain the documented default.
        }
    }
    return config;
}

bool ArenaConfig::save(const std::filesystem::path& path) const
{
    std::ofstream output(path, std::ios::trunc);
    if (!output)
    {
        return false;
    }
    output << "# ArenaGame settings\n"
           << "mouse_sensitivity=" << mouseSensitivity << '\n'
           << "invert_mouse_y=" << (invertMouseY ? "true" : "false") << '\n'
           << "telemetry_enabled=" << (telemetryEnabled ? "true" : "false") << '\n'
           << "start_paused=" << (startPaused ? "true" : "false") << '\n'
           << "max_simulation_ticks=" << maxSimulationTicksPerFrame << '\n';
    return static_cast<bool>(output);
}

} // namespace Arena
