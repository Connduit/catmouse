#include "watch.hpp"

#include "anti_cheat_status.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace arena::anticheat
{

const char* describe(arena::Integrity integrity)
{
    using enum arena::Integrity;
    switch (integrity)
    {
    case unchecked:
        return "Awaiting ArenaLab";
    case verified:
        return "SHA-256 matches build manifest";
    case mismatch:
        return "Executable hash mismatch";
    case manifestUnavailable:
        return "Manifest missing or invalid";
    case executableUnavailable:
        return "Cannot read executable";
    }
    return "Unavailable";
}

const char* describe(arena::CheckState state)
{
    using enum arena::CheckState;
    switch (state)
    {
    case unavailable:
        return "Unavailable";
    case baseline:
        return "Baseline captured";
    case normal:
        return "Checks passed";
    case suspicious:
        return "Suspicious";
    }
    return "Unavailable";
}

Watch::Watch(const std::filesystem::path& directory)
    : log_(directory / "ArenaAntiCheat.log", std::ios::app),
      monitor_(directory, std::clog), statusPath_(directory / arena::antiCheatStatusFile)
{
    const auto configPath = directory / "ArenaAntiCheat.behavior.conf";
    std::error_code error;
    if (std::filesystem::exists(configPath, error))
    {
        if (const auto config = arena::loadBehaviorConfig(configPath))
        {
            behaviorConfig_ = *config;
        }
        else
        {
            record("behavior", "WARN", "Invalid behavior configuration. Using defaults");
        }
    }
}

void Watch::start(double now)
{
    active = true;
    started = now;
    nextPoll_ = now;
    target = {};
    resetTarget();
    integrity = arena::Integrity::unchecked;
    record("lifecycle", "INFO", "Monitoring started");
}

void Watch::stop()
{
    if (active)
    {
        active = false;
        publish("stopped");
        record("lifecycle", "INFO", "Monitoring stopped");
    }
}

void Watch::update(double now)
{
    if (!active || now < nextPoll_)
    {
        return;
    }
    nextPoll_ = now + 1;
    publish(checks[lifecycle].enabled ? "monitoring" : "stopped");

    const auto current = monitor_.observe();
    const bool changed = target != current;
    if (changed)
    {
        resetTarget();
        if (target.status == arena::TargetStatus::detected)
        {
            record("process", "INFO", "ArenaLab no longer observed (PID " + std::to_string(target.pid) + ")");
        }
        if (current.status == arena::TargetStatus::detected)
        {
            record("process", "INFO", "ArenaLab detected (PID " + std::to_string(current.pid) + ")", current.executable);
        }
        else if (current.status == arena::TargetStatus::scanUnavailable)
        {
            record("process", "WARN", "Process query unavailable");
        }
    }
    target = current;
    if (target.status != arena::TargetStatus::detected)
    {
        return;
    }
    if (checks[executable].enabled)
    {
        const auto result = arena::verifyExecutable(target.executable);
        using enum arena::Integrity;
        if (result != integrity && result != mismatch)
        {
            record("executable", result == verified ? "INFO" : "WARN", describe(result));
        }
        integrity = result;
        if (result == mismatch)
        {
            report(executable, {arena::CheckState::suspicious, "SHA-256 from build manifest",
                                "Executable hash mismatch", "On-disk digest differs"});
        }
        else
        {
            report(executable, {result == verified ? arena::CheckState::normal
                                                   : arena::CheckState::unavailable});
        }
    }
    auto snapshot = arena::sampleProcess(target.pid, target.executable,
                                         checks[modules].enabled, checks[runtime].enabled);
    if (checks[runtime].enabled)
    {
        report(runtime, runtime_.inspect(std::move(snapshot.code)));
    }
    if (checks[modules].enabled)
    {
        const auto changes = modules_.inspect(std::move(snapshot.modules), trustedRoots_);
        for (const auto& module : changes.loaded)
        {
            record("modules", "INFO", "Module loaded", module);
        }
        for (const auto& module : changes.unloaded)
        {
            record("modules", "INFO", "Module unloaded", module);
        }
        report(modules, changes.finding);
    }
    if (behaviorEnabled)
    {
        updateBehavior();
    }
    if (checks[health].enabled || checks[ammunition].enabled || checks[lifecycle].enabled)
    {
        const auto sample = arena::readTelemetry(
            arena::telemetryPath(target.executable.parent_path(), target.pid));
        report(health, sample ? arena::checkHealth(*sample) : arena::Finding{});
        report(ammunition, sample ? arena::checkAmmo(*sample) : arena::Finding{});
        report(lifecycle, sample && !heartbeatFailed_ && statusPath_.parent_path() == target.executable.parent_path()
                              ? arena::checkHeartbeat(*sample)
                              : arena::Finding{});
    }
}

void Watch::toggle(Category category)
{
    auto& check = checks[category];
    check.enabled = !check.enabled;
    check.state = arena::CheckState::unavailable;
    check.lastFinding.clear();
    check.sampled = false;
    if (category == executable)
    {
        integrity = arena::Integrity::unchecked;
    }
    if (category == lifecycle && !check.enabled && active)
    {
        publish("stopped");
    }
}

void Watch::toggleBehavior()
{
    behaviorEnabled = !behaviorEnabled;
    resetBehavior();
    record("behavior", "INFO", behaviorEnabled ? "Behavioral analysis enabled" : "Behavioral analysis disabled");
}

const char* Watch::behaviorStatus() const
{
    if (!behaviorEnabled)
        return "Disabled";
    if (!active)
        return "Paused";
    if (!behaviorAvailable)
        return "Telemetry unavailable";
    switch (behaviorSummary.status)
    {
    case arena::BehaviorStatus::insufficient:
        return "Insufficient data";
    case arena::BehaviorStatus::normal:
        return "Below suspicion threshold";
    case arena::BehaviorStatus::suspicious:
        return "Suspicious window";
    }
    return "Telemetry unavailable";
}

void Watch::resetBehavior()
{
    behavior_ = arena::BehaviorAnalyzer(behaviorConfig_);
    behaviorAvailable = false;
    behaviorSummary = {};
    completedBehaviorWindow_ = false;
}

void Watch::updateBehavior()
{
    const auto frames = arena::readAimFrames(
        arena::aimTelemetryPath(target.executable.parent_path(), target.pid));
    if (!frames)
    {
        if (behaviorAvailable)
        {
            record("behavior", "INFO", "Aim telemetry unavailable");
        }
        behaviorAvailable = false;
        completedBehaviorWindow_ = false;
        behaviorSummary = {};
        behavior_.disconnect();
        return;
    }
    if (!behaviorAvailable)
    {
        record("behavior", "INFO", "Aim telemetry available");
    }
    behaviorAvailable = true;
    const std::size_t first = behavior_.totalSamples() ? 0 : frames->size() - 1;
    for (std::size_t i = first; i < frames->size(); ++i)
    {
        const auto epoch = behavior_.continuityEpoch();
        const auto result = behavior_.ingest((*frames)[i]);
        if (epoch != behavior_.continuityEpoch())
        {
            completedBehaviorWindow_ = false;
            behaviorSummary = {};
        }
        if (!result)
        {
            continue;
        }
        completedBehaviorWindow_ = true;
        behaviorSummary = *result;
        const bool suspicious = result->status == arena::BehaviorStatus::suspicious;
        if (suspicious)
        {
            ++behavioralEvents;
            ++violations;
        }
        const auto& stats = result->stats;
        std::ostringstream details;
        details << "samples=" << stats.samples << " shots=" << stats.shots
                << " hits=" << stats.hits << " acquisitions=" << stats.acquisitions
                << " switches=" << stats.switches << " tracking=" << stats.trackingRatio
                << " peak_deg_s=" << stats.peakSpeed << " score=" << result->score;
        for (const auto& observation : result->observations)
        {
            details << "; " << observation;
        }
        const std::string title = suspicious ? "Suspicious aim window" : result->status == arena::BehaviorStatus::normal ? "Aim window below threshold"
                                                                                                                         : "Aim window had insufficient data";
        recentBehavior.push_front({title + " | " + std::to_string(result->score) +
                                       " points, " + std::to_string(stats.hits) + "/" +
                                       std::to_string(stats.shots) + " hits",
                                   suspicious});
        if (recentBehavior.size() > 4)
        {
            recentBehavior.pop_back();
        }
        record("behavior", suspicious ? "SUSPICIOUS" : "INFO", title, target.executable,
               suspicious ? "Aim evidence below the configured aggregate threshold" : "",
               details.str());
    }
    if (!completedBehaviorWindow_)
    {
        behaviorSummary.stats = behavior_.current().stats;
    }
}

void Watch::resetTarget()
{
    resetBehavior();
    integrity = arena::Integrity::unchecked;
    runtime_ = {};
    modules_ = {};
    for (auto& check : checks)
    {
        check.state = arena::CheckState::unavailable;
        check.lastFinding.clear();
        check.sampled = false;
    }
}

void Watch::report(Category category, const arena::Finding& finding)
{
    auto& check = checks[category];
    if (!check.enabled)
    {
        return;
    }
    if (category != executable && finding.state != arena::CheckState::suspicious &&
        (!check.sampled || check.state != finding.state))
    {
        record(names[category], "INFO", describe(finding.state));
    }
    check.sampled = true;
    check.state = finding.state;
    if (finding.state == arena::CheckState::normal)
    {
        check.lastFinding.clear();
    }
    if (finding.state != arena::CheckState::suspicious)
    {
        return;
    }
    const auto key = category == lifecycle || category == modules ? finding.observed : finding.reason;
    if (key == check.lastFinding)
    {
        return;
    }
    check.lastFinding = key;
    ++check.count;
    ++violations;
    record(names[category], "SUSPICIOUS", finding.reason, target.executable,
           finding.expected, finding.observed);
}

void Watch::record(const char* category, const char* severity, std::string message,
                   const std::filesystem::path& executable,
                   const std::string& expected, const std::string& observed)
{
    const auto timestamp = arena::unixMilliseconds();
    log_ << "unix_ms=" << timestamp << " category=" << std::quoted(category) << " severity=" << severity
         << " reason=" << std::quoted(message);
    if (!expected.empty() || !observed.empty())
    {
        log_ << " expected=" << std::quoted(expected) << " observed=" << std::quoted(observed);
    }
    if (!executable.empty())
    {
        log_ << " executable=" << executable;
    }
    log_ << std::endl;
    events.push_front({std::string(category) + " | " + message, std::string_view(severity) != "INFO"});
    if (events.size() > 5)
    {
        events.pop_back();
    }
}

void Watch::publish(const char* state)
{
    auto temporary = statusPath_;
    temporary += ".tmp";
    std::error_code error;
    std::ofstream output(temporary, std::ios::trunc);
    output << "arena-status-v1 " << state << ' ' << arena::unixMilliseconds() << '\n';
    output.close();
    if (output)
    {
        std::filesystem::rename(temporary, statusPath_, error);
    }
    const bool failed = !output || static_cast<bool>(error);
    if (failed != heartbeatFailed_)
    {
        record("lifecycle", failed ? "WARN" : "INFO",
               failed ? "Could not publish monitoring status" : "Monitoring status publication restored");
        heartbeatFailed_ = failed;
    }
}

} // namespace arena::anticheat
