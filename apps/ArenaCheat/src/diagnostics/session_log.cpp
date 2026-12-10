#include "session_log.hpp"

#include <chrono>
#include <iostream>

namespace Arena::Cheat
{
namespace
{

const char* describe(TARGET_STATUS status)
{
    switch (status)
    {
    case TARGET_STATUS::DETECTED:
        return "detected";
    case TARGET_STATUS::NOT_RUNNING:
        return "not-detected";
    case TARGET_STATUS::SCAN_UNAVAILABLE:
        return "scan-unavailable";
    }
    return "unknown";
}

const char* describe(SnapshotStatus status)
{
    switch (status)
    {
    case SnapshotStatus::OK:
        return "ok";
    case SnapshotStatus::NOT_ATTACHED:
        return "not-attached";
    case SnapshotStatus::ANCHOR_MISSING:
        return "anchor-missing";
    case SnapshotStatus::SIMULATION_UNBOUND:
        return "simulation-unbound";
    case SnapshotStatus::READ_FAILED:
        return "read-failed";
    }
    return "unknown";
}

} // namespace

SessionLog::SessionLog(const std::filesystem::path& directory)
    : file_(directory / "ArenaCheat.log", std::ios::app)
{
}

std::ostream& SessionLog::output()
{
    return file_ ? static_cast<std::ostream&>(file_) : std::clog;
}

void SessionLog::observe(TARGET_STATUS status, std::uint32_t pid, SnapshotStatus memory)
{
    const auto current = std::tuple{status, pid, memory};
    if (previous_ == current)
    {
        return;
    }
    previous_ = current;
    using namespace std::chrono;
    const auto timestamp = duration_cast<milliseconds>(system_clock::now().time_since_epoch());
    auto& log = output();
    log << "arena-target unix_ms=" << timestamp.count() << " status=" << describe(status);
    if (status == TARGET_STATUS::DETECTED)
    {
        log << " pid=" << pid << " memory=" << describe(memory);
    }
    log << std::endl;
}

void SessionLog::featureChanged(const char* feature, bool enabled)
{
    output() << "arena-write " << feature << '=' << (enabled ? "on" : "off") << std::endl;
}

} // namespace Arena::Cheat
