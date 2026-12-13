#include "watch.hpp"

#include "anti_cheat_status.hpp"
#include "telemetry_file.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace Arena::anticheat
{
namespace
{

EVIDENCE_KIND evidenceKind(CATEGORY category)
{
    switch (category)
    {
    case EXECUTABLE:
        return EVIDENCE_KIND::EXECUTABLE;
    case RUNTIME:
        return EVIDENCE_KIND::RUNTIME;
    case MODULES:
        return EVIDENCE_KIND::MODULE;
    case HEALTH:
        return EVIDENCE_KIND::HEALTH;
    case AMMUNITION:
        return EVIDENCE_KIND::AMMUNITION;
    case LIFECYCLE:
        return EVIDENCE_KIND::TELEMETRY;
    case CATEGORY_COUNT:
        break;
    }
    return EVIDENCE_KIND::TELEMETRY;
}

} // namespace

const char* describe(Arena::INTEGRITY integrity)
{
    using enum Arena::INTEGRITY;
    switch (integrity)
    {
    case UNCHECKED:
        return "Awaiting ArenaGame";
    case VERIFIED:
        return "SHA-256 matches build manifest";
    case MISMATCH:
        return "Executable hash mismatch";
    case MANIFEST_UNAVAILABLE:
        return "Manifest missing or invalid";
    case EXECUTABLE_UNAVAILABLE:
        return "Cannot read executable";
    }
    return "Unavailable";
}

const char* describe(Arena::CHECK_STATE state)
{
    using enum Arena::CHECK_STATE;
    switch (state)
    {
    case UNAVAILABLE:
        return "Unavailable";
    case BASELINE:
        return "Baseline captured";
    case NORMAL:
        return "Checks passed";
    case SUSPICIOUS:
        return "Suspicious";
    }
    return "Unavailable";
}

Watch::Watch(const std::filesystem::path& directory)
    : log_(directory / "ArenaAntiCheat.log", std::ios::app),
      monitor_(directory, std::clog), statusPath_(directory / Arena::antiCheatStatusFile)
{
    const auto configPath = directory / "ArenaAntiCheat.behavior.conf";
    std::error_code error;
    if (std::filesystem::exists(configPath, error))
    {
        if (const auto config = Arena::loadBehaviorConfig(configPath))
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
    integrity = Arena::INTEGRITY::UNCHECKED;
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
    publish(checks[LIFECYCLE].enabled ? "monitoring" : "stopped");

    const auto current = monitor_.observe();
    const bool changed = target != current;
    if (changed)
    {
        resetTarget();
        if (target.status == Arena::TARGET_STATUS::DETECTED)
        {
            record("process", "INFO", "ArenaGame no longer observed (PID " + std::to_string(target.pid) + ")");
        }
        if (current.status == Arena::TARGET_STATUS::DETECTED)
        {
            record("process", "INFO", "ArenaGame detected (PID " + std::to_string(current.pid) + ")", current.executable);
        }
        else if (current.status == Arena::TARGET_STATUS::SCAN_UNAVAILABLE)
        {
            record("process", "WARN", "Process query unavailable");
        }
    }
    target = current;
    if (target.status != Arena::TARGET_STATUS::DETECTED)
    {
        return;
    }
    if (checks[EXECUTABLE].enabled)
    {
        const auto result = Arena::verifyExecutable(target.executable);
        using enum Arena::INTEGRITY;
        if (result != integrity && result != MISMATCH)
        {
            record("executable", result == VERIFIED ? "INFO" : "WARN", describe(result));
        }
        integrity = result;
        if (result == MISMATCH)
        {
            report(EXECUTABLE, {Arena::CHECK_STATE::SUSPICIOUS, "SHA-256 from build manifest",
                                "Executable hash mismatch", "On-disk digest differs"});
        }
        else
        {
            report(EXECUTABLE, {result == VERIFIED ? Arena::CHECK_STATE::NORMAL
                                                   : Arena::CHECK_STATE::UNAVAILABLE});
        }
    }
    auto snapshot = Arena::sampleProcess(target.pid, target.executable,
                                         checks[MODULES].enabled, checks[RUNTIME].enabled);
    if (checks[RUNTIME].enabled)
    {
        report(RUNTIME, runtime_.inspect(std::move(snapshot.code)));
    }
    if (checks[MODULES].enabled)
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
        report(MODULES, changes.finding);
    }
    if (behaviorEnabled)
    {
        updateBehavior();
    }
    if (checks[HEALTH].enabled || checks[AMMUNITION].enabled || checks[LIFECYCLE].enabled)
    {
        const auto sample = Arena::readTelemetry(
            Arena::telemetryPath(target.executable.parent_path(), target.pid));
        report(HEALTH, sample ? Arena::checkHealth(*sample) : Arena::Finding{});
        report(AMMUNITION, sample ? Arena::checkAmmo(*sample) : Arena::Finding{});
        report(LIFECYCLE, sample && !heartbeatFailed_ && statusPath_.parent_path() == target.executable.parent_path()
                              ? Arena::checkHeartbeat(*sample)
                              : Arena::Finding{});
        if (sample)
        {
            report(LIFECYCLE, Arena::checkTelemetryContinuity(*sample, lastTelemetryTimestamp_));
            lastTelemetryTimestamp_ = sample->timestamp;
        }
    }
}

void Watch::toggle(CATEGORY category)
{
    auto& check = checks[category];
    check.enabled = !check.enabled;
    check.state = Arena::CHECK_STATE::UNAVAILABLE;
    check.lastFinding.clear();
    check.sampled = false;
    if (category == EXECUTABLE)
    {
        integrity = Arena::INTEGRITY::UNCHECKED;
    }
    if (category == LIFECYCLE && !check.enabled && active)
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
    case Arena::BEHAVIOR_STATUS::INSUFFICIENT:
        return "Insufficient data";
    case Arena::BEHAVIOR_STATUS::NORMAL:
        return "Below suspicion threshold";
    case Arena::BEHAVIOR_STATUS::SUSPICIOUS:
        return "Suspicious window";
    }
    return "Telemetry unavailable";
}

void Watch::resetBehavior()
{
    behavior_ = Arena::BehaviorAnalyzer(behaviorConfig_);
    behaviorAvailable = false;
    behaviorSummary = {};
    completedBehaviorWindow_ = false;
}

void Watch::updateBehavior()
{
    const auto frames = Arena::readAimFrames(
        Arena::aimTelemetryPath(target.executable.parent_path(), target.pid));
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
    if (frames->empty())
    {
        // An empty snapshot is not currently published by ArenaGame, but
        // treating it as unavailable keeps this reader safe if that contract
        // changes or a truncated file is observed.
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
        const bool suspicious = result->status == Arena::BEHAVIOR_STATUS::SUSPICIOUS;
        if (suspicious)
        {
            ++behavioralEvents;
            ++violations;
        }
        const std::string title = suspicious
                                       ? "Suspicious aim window"
                                       : result->status == Arena::BEHAVIOR_STATUS::NORMAL
                                             ? "Aim window below threshold"
                                             : "Aim window had insufficient data";
        if (suspicious)
        {
            scorer_.observeBehaviorWindow(true, title);
        }
        else if (result->status == Arena::BEHAVIOR_STATUS::NORMAL)
        {
            scorer_.observeBehaviorWindow(false, title);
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
    integrity = Arena::INTEGRITY::UNCHECKED;
    runtime_ = {};
    modules_ = {};
    lastTelemetryTimestamp_.reset();
    scorer_.reset();
    for (auto& check : checks)
    {
        check.state = Arena::CHECK_STATE::UNAVAILABLE;
        check.lastFinding.clear();
        check.sampled = false;
    }
}

void Watch::report(CATEGORY category, const Arena::Finding& finding)
{
    auto& check = checks[category];
    if (!check.enabled)
    {
        return;
    }
    if (category != EXECUTABLE && finding.state != Arena::CHECK_STATE::SUSPICIOUS &&
        (!check.sampled || check.state != finding.state))
    {
        record(names[category], "INFO", describe(finding.state));
    }
    check.sampled = true;
    check.state = finding.state;
    if (finding.state == Arena::CHECK_STATE::NORMAL)
    {
        check.lastFinding.clear();
    }
    if (finding.state != Arena::CHECK_STATE::SUSPICIOUS)
    {
        return;
    }
    const auto key = category == LIFECYCLE || category == MODULES ? finding.observed : finding.reason;
    if (key == check.lastFinding)
    {
        return;
    }
    check.lastFinding = key;
    ++check.count;
    ++violations;
    scorer_.observe(evidenceKind(category), finding.reason);
    record(names[category], "SUSPICIOUS", finding.reason, target.executable,
           finding.expected, finding.observed);
}

void Watch::record(const char* category, const char* severity, std::string message,
                   const std::filesystem::path& executable,
                   const std::string& expected, const std::string& observed)
{
    const auto timestamp = Arena::unixMilliseconds();
    log_ << "unix_ms=" << timestamp << " category=" << std::quoted(category) << " severity=" << severity
         << " reason=" << std::quoted(message);
    if (!expected.empty() || !observed.empty())
    {
        log_ << " expected=" << std::quoted(expected) << " observed=" << std::quoted(observed);
    }
    if (!executable.empty())
    {
        log_ << " executable=" << std::quoted(executable.string());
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
    std::ofstream output(temporary, std::ios::trunc);
    output << "arena-status-v1 " << state << ' ' << Arena::unixMilliseconds() << '\n';
    output.close();
    const bool failed = !output || !Arena::replaceTelemetryFile(temporary, statusPath_);
    if (failed != heartbeatFailed_)
    {
        record("lifecycle", failed ? "WARN" : "INFO",
               failed ? "Could not publish monitoring status" : "Monitoring status publication restored");
        heartbeatFailed_ = failed;
    }
}

} // namespace Arena::anticheat
