#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace arena
{

enum class Integrity
{
    unchecked,
    verified,
    mismatch,
    manifestUnavailable,
    executableUnavailable
};

std::optional<std::string> sha256File(const std::filesystem::path& file);
Integrity verifyExecutable(const std::filesystem::path& executable);

} // namespace arena
