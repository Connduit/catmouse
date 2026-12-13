#include "runtime_checks.hpp"

#include <algorithm>
#include <utility>

namespace Arena
{

Finding RuntimeCheck::inspect(std::optional<CodeSnapshot> snapshot)
{
    if (!snapshot || snapshot->empty())
    {
        return {CHECK_STATE::UNAVAILABLE};
    }
    if (!baseline_)
    {
        baseline_ = std::move(snapshot);
        return {CHECK_STATE::BASELINE};
    }
    if (*snapshot == *baseline_)
    {
        return {CHECK_STATE::NORMAL};
    }
    return {CHECK_STATE::SUSPICIOUS, "original executable mappings and bytes",
            "main executable mappings or bytes changed",
            "Executable memory differs from the first readable sample"};
}

ModuleChanges ModuleCheck::inspect(std::optional<ModuleSet> snapshot, const ModuleSet& trustedRoots)
{
    if (!snapshot || snapshot->empty())
    {
        return {};
    }
    if (!baseline_)
    {
        previous_ = *snapshot;
        baseline_ = std::move(snapshot);
        return {{CHECK_STATE::BASELINE}};
    }
    ModuleChanges changes{{CHECK_STATE::NORMAL}};
    for (const auto& module : *snapshot)
    {
        if (!previous_.contains(module))
        {
            changes.loaded.insert(module);
        }
        if (baseline_->contains(module))
        {
            continue;
        }
        const bool trusted = std::ranges::any_of(trustedRoots, [&](const auto& root)
                                                 {
                                                     const auto relative = module.lexically_normal().lexically_relative(root);
                                                     return !relative.empty() && *relative.begin() != "..";
                                                 });
        if (!trusted)
        {
            if (changes.finding.state != CHECK_STATE::SUSPICIOUS)
            {
                changes.finding = {CHECK_STATE::SUSPICIOUS, "startup modules or system library paths", {}, "Unfamiliar module present after the initial inventory"};
            }
            if (!changes.finding.observed.empty())
            {
                changes.finding.observed += ", ";
            }
            const auto name = module.u8string();
            changes.finding.observed.append(name.begin(), name.end());
        }
    }
    for (const auto& module : previous_)
    {
        if (!snapshot->contains(module))
        {
            changes.unloaded.insert(module);
        }
    }
    previous_ = std::move(*snapshot);
    return changes;
}

Finding checkHealth(const GameplayTelemetry& sample)
{
    if (sample.health < 0 || sample.health > sample.maxHealth ||
        sample.health > sample.expectedHealth)
    {
        return {CHECK_STATE::SUSPICIOUS, "0.." + std::to_string(sample.maxHealth) + ", ledger " + std::to_string(sample.expectedHealth),
                std::to_string(sample.health), "Health outside bounds or restored without a game event"};
    }
    return {CHECK_STATE::NORMAL};
}

Finding checkAmmo(const GameplayTelemetry& sample)
{
    if (sample.rounds < 0 || sample.rounds > sample.maxRounds ||
        sample.reserve < 0 || sample.reserve > sample.maxReserve ||
        sample.rounds > sample.expectedRounds || sample.reserve > sample.expectedReserve)
    {
        return {CHECK_STATE::SUSPICIOUS, "magazine 0.." + std::to_string(sample.maxRounds) + ", reserve 0.." + std::to_string(sample.maxReserve) + ", ledger " + std::to_string(sample.expectedRounds) + "/" + std::to_string(sample.expectedReserve),
                std::to_string(sample.rounds) + "/" + std::to_string(sample.reserve),
                "Ammunition outside bounds or restored without a game event"};
    }
    return {CHECK_STATE::NORMAL};
}

Finding checkHeartbeat(const GameplayTelemetry& sample)
{
    if (sample.heartbeatLosses)
    {
        return {CHECK_STATE::SUSPICIOUS, "fresh heartbeat or explicit stop",
                std::to_string(sample.heartbeatLosses) + " loss transition(s)",
                "ArenaGame observed an unexpected monitoring interruption"};
    }
    return {sample.heartbeatSeen ? CHECK_STATE::NORMAL : CHECK_STATE::UNAVAILABLE};
}

Finding checkTelemetryContinuity(const GameplayTelemetry& sample,
                                 std::optional<long long> previousTimestamp)
{
    if (!previousTimestamp)
    {
        return {CHECK_STATE::BASELINE};
    }
    if (sample.timestamp <= *previousTimestamp)
    {
        return {CHECK_STATE::SUSPICIOUS, "strictly increasing gameplay telemetry timestamps",
                std::to_string(sample.timestamp), "Gameplay telemetry was replayed or did not advance"};
    }
    return {CHECK_STATE::NORMAL};
}

} // namespace Arena
