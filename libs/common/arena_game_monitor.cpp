#include "arena_game_monitor.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

#include <memory>

#include <algorithm>
#include <chrono>
#include <ostream>

namespace Arena
{
namespace
{

namespace fs = std::filesystem;

constexpr auto executable = L"ArenaGame.exe";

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

} // namespace

ArenaGameMonitor::ArenaGameMonitor(fs::path applicationDirectory, std::ostream& log)
    : log_(log)
{
    applicationDirectory = applicationDirectory.lexically_normal();
    if (!applicationDirectory.has_filename())
    {
        applicationDirectory = applicationDirectory.parent_path();
    }
    expectedPaths_.push_back(applicationDirectory / executable);

    // Resolve the build root for bin/ and bin/<configuration>/ layouts.
    auto buildDirectory = applicationDirectory;
    if (buildDirectory.filename() == "Debug" || buildDirectory.filename() == "Release")
    {
        buildDirectory = buildDirectory.parent_path();
    }
    if (buildDirectory.filename() == "bin")
    {
        buildDirectory = buildDirectory.parent_path();
    }
    const auto buildRoot = buildDirectory.parent_path();
    for (const auto* name : {"Debug", "Release", "debug", "debug-game", "release"})
    {
        const auto output = buildRoot / name;
        for (const auto& binaryDirectory : {output, output / "bin"})
        {
            expectedPaths_.push_back(binaryDirectory / executable);
            expectedPaths_.push_back(binaryDirectory / "Debug" / executable);
            expectedPaths_.push_back(binaryDirectory / "Release" / executable);
        }
    }
}

bool ArenaGameMonitor::isExpectedExecutable(const fs::path& path) const
{
    return std::ranges::any_of(expectedPaths_, [&](const fs::path& expected)
                               {
                                   std::error_code error;
                                   return fs::equivalent(path, expected, error);
                               });
}

TargetObservation ArenaGameMonitor::refresh()
{
    const auto result = observe();
    if (!hasObservation_ || result != previous_)
    {
        using namespace std::chrono;
        const auto timestamp = duration_cast<milliseconds>(system_clock::now().time_since_epoch());
        log_ << "arena-target unix_ms=" << timestamp.count() << " status=" << describe(result.status);
        if (result.status == TARGET_STATUS::DETECTED)
        {
            log_ << " pid=" << result.pid;
        }
        log_ << std::endl;
        previous_ = result;
        hasObservation_ = true;
    }
    return result;
}

TargetObservation ArenaGameMonitor::observe() const
{
    // Only query executable identity for detection. Hold no process handle between scans.
    std::uint32_t found{};
    fs::path executablePath;
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
    {
        return {TARGET_STATUS::SCAN_UNAVAILABLE};
    }
    const std::unique_ptr<void, decltype(&CloseHandle)> snapshotOwner(snapshot, CloseHandle);
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (!Process32FirstW(snapshot, &entry))
    {
        return {TARGET_STATUS::SCAN_UNAVAILABLE};
    }
    do
    {
        if (_wcsicmp(entry.szExeFile, executable) != 0)
        {
            continue;
        }
        const std::unique_ptr<void, decltype(&CloseHandle)> process(
            OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID), CloseHandle);
        if (!process)
        {
            continue;
        }
        std::wstring path(32768, L'\0');
        auto length = static_cast<DWORD>(path.size());
        if (QueryFullProcessImageNameW(process.get(), 0, path.data(), &length))
        {
            path.resize(length);
            if (isExpectedExecutable(path) && (found == 0 || entry.th32ProcessID < found))
            {
                found = entry.th32ProcessID;
                executablePath = path;
            }
        }
    } while (Process32NextW(snapshot, &entry));
    if (GetLastError() != ERROR_NO_MORE_FILES)
    {
        return {TARGET_STATUS::SCAN_UNAVAILABLE};
    }
    return found ? TargetObservation{TARGET_STATUS::DETECTED, found, executablePath} : TargetObservation{};
}

} // namespace Arena
