#pragma once

#include "gameplay_telemetry.hpp"

#include <cstddef>
#include <set>
#include <vector>

namespace Arena
{

enum class CHECK_STATE
{
    UNAVAILABLE,
    BASELINE,
    NORMAL,
    SUSPICIOUS
};

struct Finding
{
    CHECK_STATE state{CHECK_STATE::UNAVAILABLE};
    std::string expected, observed, reason;
};

using ModuleSet = std::set<std::filesystem::path>;
using CodeSnapshot = std::vector<std::pair<std::uintptr_t, std::vector<std::byte>>>;

struct ProcessSnapshot
{
    std::optional<ModuleSet> modules;
    std::optional<CodeSnapshot> code;
};

ProcessSnapshot sampleProcess(std::uint32_t pid, const std::filesystem::path& executable,
                              bool modules, bool code);

class RuntimeCheck
{
public:
    Finding inspect(std::optional<CodeSnapshot> snapshot);

private:
    std::optional<CodeSnapshot> baseline_;
};

struct ModuleChanges
{
    Finding finding;
    ModuleSet loaded, unloaded;
};

class ModuleCheck
{
public:
    ModuleChanges inspect(std::optional<ModuleSet> snapshot, const ModuleSet& trustedRoots);

private:
    std::optional<ModuleSet> baseline_;
    ModuleSet previous_;
};

ModuleSet systemModuleRoots();
Finding checkHealth(const GameplayTelemetry& sample);
Finding checkAmmo(const GameplayTelemetry& sample);
Finding checkHeartbeat(const GameplayTelemetry& sample);
Finding checkTelemetryContinuity(const GameplayTelemetry& sample,
                                 std::optional<long long> previousTimestamp);

} // namespace Arena
