#include "process_manager.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

#include <memory>

#include <algorithm>
#include <utility>

namespace Arena::Cheat
{
namespace
{

namespace fs = std::filesystem;

constexpr auto executable = L"ArenaLab.exe";

} // namespace

ProcessManager::ProcessManager(fs::path applicationDirectory)
{
    applicationDirectory = applicationDirectory.lexically_normal();
    if (!applicationDirectory.has_filename())
    {
        applicationDirectory = applicationDirectory.parent_path();
    }
    expectedPaths_.push_back(applicationDirectory / executable);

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

bool ProcessManager::isExpectedExecutable(const fs::path& path) const
{
    return std::ranges::any_of(expectedPaths_, [&](const fs::path& expected)
                               {
                                   std::error_code error;
                                   return fs::equivalent(path, expected, error);
                               });
}

TargetProcess ProcessManager::scan() const
{
    std::uint32_t found{};
    fs::path foundPath;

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
            const fs::path candidate(path);
            if (isExpectedExecutable(candidate) && (found == 0 || entry.th32ProcessID < found))
            {
                found = entry.th32ProcessID;
                foundPath = candidate;
            }
        }
    } while (Process32NextW(snapshot, &entry));
    if (GetLastError() != ERROR_NO_MORE_FILES)
    {
        return {TARGET_STATUS::SCAN_UNAVAILABLE};
    }

    if (found)
    {
        return {TARGET_STATUS::DETECTED, found, std::move(foundPath)};
    }
    return {};
}

} // namespace Arena::Cheat
