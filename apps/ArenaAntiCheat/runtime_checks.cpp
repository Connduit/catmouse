#include "runtime_checks.hpp"

#include <algorithm>
#include <utility>

namespace arena
{

Finding RuntimeCheck::inspect(std::optional<CodeSnapshot> snapshot)
{
    if (!snapshot || snapshot->empty())
    {
        return {CheckState::unavailable};
    }
    if (!baseline_)
    {
        baseline_ = std::move(snapshot);
        return {CheckState::baseline};
    }
    if (*snapshot == *baseline_)
    {
        return {CheckState::normal};
    }
    return {CheckState::suspicious, "original executable mappings and bytes",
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
        return {{CheckState::baseline}};
    }
    ModuleChanges changes{{CheckState::normal}};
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
            if (changes.finding.state != CheckState::suspicious)
            {
                changes.finding = {CheckState::suspicious, "startup modules or system library paths", {}, "Unfamiliar module present after the initial inventory"};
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
        return {CheckState::suspicious, "0.." + std::to_string(sample.maxHealth) + ", ledger " + std::to_string(sample.expectedHealth),
                std::to_string(sample.health), "Health outside bounds or restored without a game event"};
    }
    return {CheckState::normal};
}

Finding checkAmmo(const GameplayTelemetry& sample)
{
    if (sample.rounds < 0 || sample.rounds > sample.maxRounds ||
        sample.reserve < 0 || sample.reserve > sample.maxReserve ||
        sample.rounds > sample.expectedRounds || sample.reserve > sample.expectedReserve)
    {
        return {CheckState::suspicious, "magazine 0.." + std::to_string(sample.maxRounds) + ", reserve 0.." + std::to_string(sample.maxReserve) + ", ledger " + std::to_string(sample.expectedRounds) + "/" + std::to_string(sample.expectedReserve),
                std::to_string(sample.rounds) + "/" + std::to_string(sample.reserve),
                "Ammunition outside bounds or restored without a game event"};
    }
    return {CheckState::normal};
}

Finding checkHeartbeat(const GameplayTelemetry& sample)
{
    if (sample.heartbeatLosses)
    {
        return {CheckState::suspicious, "fresh heartbeat or explicit stop",
                std::to_string(sample.heartbeatLosses) + " loss transition(s)",
                "ArenaLab observed an unexpected monitoring interruption"};
    }
    return {sample.heartbeatSeen ? CheckState::normal : CheckState::unavailable};
}

} // namespace arena
