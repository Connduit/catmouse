#include "signature_config.hpp"

#include <fstream>
#include <sstream>
#include <utility>

namespace Arena::Cheat
{
namespace
{

bool parseByte(std::string_view token, std::uint8_t& value)
{
    if (token.size() != 2 || token == "??")
    {
        return false;
    }
    try
    {
        const auto parsed = std::stoul(std::string(token), nullptr, 16);
        if (parsed > 0xFF)
        {
            return false;
        }
        value = static_cast<std::uint8_t>(parsed);
        return true;
    }
    catch(...)
    {
        return false;
    }
}

} // namespace

SignatureConfig SignatureConfig::load(const std::filesystem::path& path)
{
    SignatureConfig config;
    std::ifstream file(path);
    if (!file)
    {
        config.parsePattern(config.pattern);
        return config;
    }

    std::string line;
    while (std::getline(file, line))
    {
        const auto separator = line.find('=');
        if (separator == std::string::npos)
        {
            continue;
        }
        const auto key = line.substr(0, separator);
        const auto value = line.substr(separator + 1);
        if (key == "signature")
        {
            config.pattern = value;
        }
        else if (key == "displacement_offset")
        {
            try
            {
                config.displacementOffset = std::stoul(value);
            }
            catch(...)
            {
            }
        }
        else if (key == "esp_enabled")
        {
            config.espEnabled = value == "1" || value == "true";
        }
        else if (key == "snaplines")
        {
            config.snaplines = value == "1" || value == "true";
        }
        else if (key == "speed_multiplier")
        {
            try
            {
                config.speedMultiplier = std::stof(value);
            }
            catch(...)
            {
            }
        }
    }

    if (!config.parsePattern(config.pattern))
    {
        config = SignatureConfig{};
        config.parsePattern(config.pattern);
    }
    if (!(config.speedMultiplier > 0.0f) || config.speedMultiplier > 100.0f)
    {
        config.speedMultiplier = 2.0f;
    }
    return config;
}

bool SignatureConfig::save(const std::filesystem::path& path) const
{
    std::ofstream file(path);
    if (!file)
    {
        return false;
    }
    file << "signature=" << pattern << '\n';
    file << "displacementOffset=" << displacementOffset << '\n';
    file << "esp_enabled=" << (espEnabled ? "1" : "0") << '\n';
    file << "snaplines=" << (snaplines ? "1" : "0") << '\n';
    file << "speedMultiplier=" << speedMultiplier << '\n';
    return static_cast<bool>(file);
}

bool SignatureConfig::parsePattern(std::string_view value)
{
    std::istringstream input{std::string(value)};
    std::vector<std::uint8_t> parsedBytes;
    std::string parsedMask;
    std::string normalized;
    std::string token;
    while (input >> token)
    {
        if (token == "??")
        {
            parsedBytes.push_back(0);
            parsedMask.push_back('?');
            continue;
        }

        std::uint8_t byte{};
        if (!parseByte(token, byte))
        {
            return false;
        }
        parsedBytes.push_back(byte);
        parsedMask.push_back('x');
    }

    if (parsedBytes.empty())
    {
        return false;
    }

    pattern = std::string(value);
    bytes = std::move(parsedBytes);
    mask = std::move(parsedMask);
    return true;
}

} // namespace Arena::Cheat
