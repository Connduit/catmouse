#include "arena_lab_monitor.hpp"

#include "entity.hpp"
#include "weapon.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

#include <memory>
#endif

#include <algorithm>
#include <charconv>
#include <chrono>
#include <ostream>

namespace arena {
namespace {

namespace fs = std::filesystem;

#ifdef _WIN32
constexpr auto executable = L"ArenaLab.exe";
#else
constexpr auto executable = "ArenaLab";
#endif

const char* describe(TargetStatus status) {
    switch (status) {
    case TargetStatus::detected: return "detected";
    case TargetStatus::notRunning: return "not-detected";
    case TargetStatus::scanUnavailable: return "scan-unavailable";
    }
    return "unknown";
}

const char* describe(MemoryReadStatus status) {
    switch (status) {
    case MemoryReadStatus::ok: return "ok";
    case MemoryReadStatus::notAttached: return "not-attached";
    case MemoryReadStatus::anchorMissing: return "anchor-missing";
    case MemoryReadStatus::simulationUnbound: return "simulation-unbound";
    case MemoryReadStatus::readFailed: return "read-failed";
    }
    return "unknown";
}

bool transitionChanged(const TargetObservation& a, const TargetObservation& b) {
    return a.status != b.status || a.pid != b.pid ||
           a.memory.status != b.memory.status;
}

} // namespace

ArenaLabMonitor::ArenaLabMonitor(fs::path applicationDirectory, std::ostream& log) : log_(log) {
    applicationDirectory = applicationDirectory.lexically_normal();
    if (!applicationDirectory.has_filename()) {
        applicationDirectory = applicationDirectory.parent_path();
    }
    expectedPaths_.push_back(applicationDirectory / executable);

    auto buildDirectory = applicationDirectory;
    if (buildDirectory.filename() == "Debug" || buildDirectory.filename() == "Release") {
        buildDirectory = buildDirectory.parent_path();
    }
    if (buildDirectory.filename() == "bin") {
        buildDirectory = buildDirectory.parent_path();
    }
    const auto buildRoot = buildDirectory.parent_path();
    for (const auto* name : {"Debug", "Release", "debug", "debug-game", "release"}) {
        const auto output = buildRoot / name;
        for (const auto& binaryDirectory : {output, output / "bin"}) {
            expectedPaths_.push_back(binaryDirectory / executable);
            expectedPaths_.push_back(binaryDirectory / "Debug" / executable);
            expectedPaths_.push_back(binaryDirectory / "Release" / executable);
        }
    }
}

bool ArenaLabMonitor::isExpectedExecutable(const fs::path& path) const {
    return std::ranges::any_of(expectedPaths_, [&](const fs::path& expected) {
        std::error_code error;
        return fs::equivalent(path, expected, error);
    });
}

TargetObservation ArenaLabMonitor::refresh() {
    const auto result = scan();
    if (!hasObservation_ || transitionChanged(result, previous_)) {
        using namespace std::chrono;
        const auto timestamp = duration_cast<milliseconds>(system_clock::now().time_since_epoch());
        log_ << "arena-target unix_ms=" << timestamp.count() << " status=" << describe(result.status);
        if (result.status == TargetStatus::detected) {
            log_ << " pid=" << result.pid << " memory=" << describe(result.memory.status);
        }
        log_ << std::endl;
        previous_ = result;
        hasObservation_ = true;
    }
    return result;
}

void ArenaLabMonitor::setInfiniteHealth(bool enabled) {
    if (infiniteHealth_ != enabled) {
        infiniteHealth_ = enabled;
        log_ << "arena-write infinite-health=" << (enabled ? "on" : "off") << std::endl;
    }
}

void ArenaLabMonitor::setInfiniteAmmo(bool enabled) {
    if (infiniteAmmo_ != enabled) {
        infiniteAmmo_ = enabled;
        log_ << "arena-write infinite-ammo=" << (enabled ? "on" : "off") << std::endl;
    }
}

bool ArenaLabMonitor::writerAttached() const {
    return reader_.writable();
}

TargetObservation ArenaLabMonitor::scan() {
    TargetObservation result;
    std::uint32_t found{};
    fs::path foundPath;

#ifdef _WIN32
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return {TargetStatus::scanUnavailable};
    }
    const std::unique_ptr<void, decltype(&CloseHandle)> snapshotOwner(snapshot, CloseHandle);
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (!Process32FirstW(snapshot, &entry)) {
        return {TargetStatus::scanUnavailable};
    }
    do {
        if (_wcsicmp(entry.szExeFile, executable) != 0) {
            continue;
        }
        const std::unique_ptr<void, decltype(&CloseHandle)> process(
            OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID), CloseHandle);
        if (!process) {
            continue;
        }
        std::wstring path(32768, L'\0');
        auto length = static_cast<DWORD>(path.size());
        if (QueryFullProcessImageNameW(process.get(), 0, path.data(), &length)) {
            path.resize(length);
            const fs::path candidate(path);
            if (isExpectedExecutable(candidate) && (found == 0 || entry.th32ProcessID < found)) {
                found = entry.th32ProcessID;
                foundPath = candidate;
            }
        }
    } while (Process32NextW(snapshot, &entry));
    if (GetLastError() != ERROR_NO_MORE_FILES) {
        return {TargetStatus::scanUnavailable};
    }
#elif defined(__linux__)
    std::error_code error;
    fs::directory_iterator entry("/proc", error);
    const fs::directory_iterator end;
    for (; !error && entry != end; entry.increment(error)) {
        const auto name = entry->path().filename().string();
        std::uint32_t pid{};
        const auto parsed = std::from_chars(name.data(), name.data() + name.size(), pid);
        if (parsed.ec != std::errc{} || parsed.ptr != name.data() + name.size()) {
            continue;
        }
        std::error_code linkError;
        const auto path = fs::read_symlink(entry->path() / "exe", linkError);
        if (!linkError && path.filename() == executable && isExpectedExecutable(path) &&
            (found == 0 || pid < found)) {
            found = pid;
            foundPath = path;
        }
    }
    if (error) {
        return {TargetStatus::scanUnavailable};
    }
#else
    return {TargetStatus::scanUnavailable};
#endif

    if (found) {
        result.status = TargetStatus::detected;
        result.pid = found;
        if (attachedPid_ != found || attachedExecutable_ != foundPath) {
            reader_.detach();
            if (reader_.attach(found, foundPath)) {
                attachedPid_ = found;
                attachedExecutable_ = foundPath;
            } else {
                attachedPid_ = 0;
                attachedExecutable_.clear();
            }
        }
        if (reader_.attached()) {
            result.memory = reader_.refresh();
            // Apply live writes when the toggles are on and the read succeeded.
            if (result.memory.status == MemoryReadStatus::ok) {
                if (infiniteHealth_) {
                    reader_.writePlayerHealth(Vitality{}.health);
                }
                if (infiniteAmmo_) {
                    reader_.writeWeaponRounds(Weapon::capacity);
                    reader_.writeWeaponReserve(Weapon{}.reserve);
                    reader_.writeWeaponReloadTime(0.0f);
                }
            }
        }
    } else if (attachedPid_ != 0) {
        reader_.detach();
        attachedPid_ = 0;
        attachedExecutable_.clear();
    }

    return result;
}

} // namespace arena
