#include "session_log.hpp"

#include <chrono>
#include <iostream>

namespace arena::cheat
{
namespace
{

const char* describe(TargetStatus status)
{
    switch (status)
    {
    case TargetStatus::detected:
        return "detected";
    case TargetStatus::notRunning:
        return "not-detected";
    case TargetStatus::scanUnavailable:
        return "scan-unavailable";
    }
    return "unknown";
}

const char* describe(MemoryReadStatus status)
{
    switch (status)
    {
    case MemoryReadStatus::ok:
        return "ok";
    case MemoryReadStatus::notAttached:
        return "not-attached";
    case MemoryReadStatus::anchorMissing:
        return "anchor-missing";
    case MemoryReadStatus::simulationUnbound:
        return "simulation-unbound";
    case MemoryReadStatus::readFailed:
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

void SessionLog::observe(TargetStatus status, std::uint32_t pid, MemoryReadStatus memory)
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
    if (status == TargetStatus::detected)
    {
        log << " pid=" << pid << " memory=" << describe(memory);
    }
    log << std::endl;
}

void SessionLog::featureChanged(const char* feature, bool enabled)
{
    output() << "arena-write " << feature << '=' << (enabled ? "on" : "off") << std::endl;
}

} // namespace arena::cheat
