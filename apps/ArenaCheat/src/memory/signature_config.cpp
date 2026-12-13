#include "signature_config.hpp"

#include <charconv>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <utility>

namespace Arena::Cheat
{
namespace
{

template <typename Number>
bool parseNumber(std::string_view value, Number& number)
{
    if (value.empty())
        return false;

    const auto end = value.data() + value.size();
    const auto result = std::from_chars(value.data(), end, number);
    return result.ec == std::errc{} && result.ptr == end;
}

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

bool parseFlag(std::string_view value, bool& flag)
{
    if (value != "0" && value != "1")
        return false;
    flag = value == "1";
    return true;
}

} // namespace

bool SignatureConfig::parsePattern(std::string_view value)
{
    std::istringstream input{std::string(value)};
    std::vector<std::uint8_t> parsedBytes;
    std::string parsedMask;
    std::string normalized;
    std::string token;
    while (input >> token)
    {
        unsigned int byte{};
        const bool wildcard = token == "?" || token == "??";
        if (!wildcard)
        {
            const auto end = token.data() + token.size();
            const auto result = std::from_chars(token.data(), end, byte, 16);
            if (token.size() != 2 || result.ec != std::errc{} || result.ptr != end)
                return false;
        }

        if (!normalized.empty())
            normalized += ' ';
        normalized += token;
        parsedBytes.push_back(static_cast<std::uint8_t>(byte));
        parsedMask += wildcard ? '?' : 'x';
    }

    if (parsedBytes.empty())
        return false;

    pattern = std::move(normalized);
    bytes = std::move(parsedBytes);
    mask = std::move(parsedMask);
    return true;
}

SignatureConfig SignatureConfig::load(const std::filesystem::path& path)
{
    SignatureConfig defaults;
    defaults.parsePattern(defaults.pattern);
    SignatureConfig config = defaults;
    std::ifstream input(path);
    std::string line;
    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;

        const auto separator = line.find('=');
        if (separator == std::string::npos)
            return defaults;

        const std::string_view entry = line;
        const auto key = entry.substr(0, separator);
        const auto value = entry.substr(separator + 1);
        bool parsed = true;
        if (key == "pattern")
            parsed = config.parsePattern(value);
        else if (key == "displacementOffset")
            parsed = parseNumber(value, config.displacementOffset);
        else if (key == "espEnabled")
            parsed = parseFlag(value, config.espEnabled);
        else if (key == "snaplines")
            parsed = parseFlag(value, config.snaplines);
        else if (key == "speedMultiplier")
            parsed = parseNumber(value, config.speedMultiplier) &&
                     std::isfinite(config.speedMultiplier);

        if (!parsed)
            return defaults;
    }

    if (!input.eof() || input.bad() || !config.valid())
        return defaults;
    return config;
}

bool SignatureConfig::save(const std::filesystem::path& path) const
{
    SignatureConfig config = *this;
    if (!config.parsePattern(pattern) || !config.valid() || !std::isfinite(speedMultiplier))
        return false;

    std::ofstream output(path);
    output.imbue(std::locale::classic());
    output << "pattern=" << config.pattern << '\n'
           << "displacementOffset=" << displacementOffset << '\n'
           << "espEnabled=" << espEnabled << '\n'
           << "snaplines=" << snaplines << '\n'
           << "speedMultiplier=" << std::setprecision(std::numeric_limits<float>::max_digits10)
           << speedMultiplier << '\n';
    output.close();
    return static_cast<bool>(output);
}

} // namespace Arena::Cheat
