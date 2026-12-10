#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace Arena
{

enum class INTEGRITY
{
    UNCHECKED,
    VERIFIED,
    MISMATCH,
    MANIFEST_UNAVAILABLE,
    EXECUTABLE_UNAVAILABLE
};

std::optional<std::string> sha256File(const std::filesystem::path& file);
INTEGRITY verifyExecutable(const std::filesystem::path& executable);

} // namespace Arena
