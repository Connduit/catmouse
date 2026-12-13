#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace Arena::Cheat
{

struct SignatureConfig
{
    std::string pattern{"DE AD BE EF 00 00"};
    std::size_t displacementOffset{2};
    bool espEnabled{true};
    bool snaplines{false};
    float speedMultiplier{2.0f};
    std::vector<std::uint8_t> bytes;
    std::string mask;

    static SignatureConfig load(const std::filesystem::path& path);

    bool save(const std::filesystem::path& path) const;
    bool parsePattern(std::string_view value);
    bool valid() const
    {
        return bytes.size() >= sizeof(std::int32_t) && bytes.size() == mask.size() &&
               displacementOffset <= bytes.size() - sizeof(std::int32_t);
    }
};

} // namespace Arena::Cheat
