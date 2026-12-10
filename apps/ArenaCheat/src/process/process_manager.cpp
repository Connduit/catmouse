#include "process_manager.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>

#include <memory>

#include <algorithm>
#include <utility>

namespace Arena::Cheat
{
namespace
{

namespace fs = std::filesystem;

} // namespace

ProcessManager::ProcessManager(fs::path applicationDirectory, fs::path executable)
    : executable_(std::move(executable))
{
    applicationDirectory = applicationDirectory.lexically_normal();
    if (!applicationDirectory.has_filename())
    {
        applicationDirectory = applicationDirectory.parent_path();
    }
    expectedPaths_.push_back(applicationDirectory / executable_);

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
            expectedPaths_.push_back(binaryDirectory / executable_);
            expectedPaths_.push_back(binaryDirectory / "Debug" / executable_);
            expectedPaths_.push_back(binaryDirectory / "Release" / executable_);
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
        if (_wcsicmp(entry.szExeFile, executable_.c_str()) != 0)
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

ProcessManager::~ProcessManager()
{
    detach();
}

bool ProcessManager::attach(std::uint32_t pid, const fs::path& executablePath)
{
    detach();
    if (pid == 0)
        return false;

    handle_ = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_QUERY_INFORMATION, FALSE, pid);
    writable_ = handle_ != nullptr;
    if (!handle_)
        handle_ = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!handle_)
        return false;

    pid_ = pid;
    executablePath_ = executablePath;
    return true;
}

void ProcessManager::detach()
{
    if (handle_)
        CloseHandle(handle_);
    handle_ = nullptr;
    pid_ = 0;
    executablePath_.clear();
    writable_ = false;
}

bool ProcessManager::matches(std::uint32_t pid, const fs::path& executablePath) const
{
    return attached() && pid_ == pid && executablePath_ == executablePath;
}

bool ProcessManager::attached() const
{
    return handle_ != nullptr;
}

bool ProcessManager::writable() const
{
    return writable_;
}

std::vector<ModuleRange> ProcessManager::moduleRanges() const
{
    std::vector<HMODULE> modules(1024);
    DWORD needed = 0;
    std::vector<ModuleRange> ranges;
    if (!EnumProcessModules(handle_, modules.data(),
                            static_cast<DWORD>(sizeof(HMODULE) * modules.size()),
                            &needed))
    {
        return ranges;
    }
    const std::size_t count =
        (std::min)(modules.size(), static_cast<std::size_t>(needed) / sizeof(HMODULE));
    for (std::size_t i = 0; i < count; ++i)
    {
        wchar_t path[32768] = {};
        const DWORD length = GetModuleFileNameExW(handle_, modules[i], path, 32768);
        if (length == 0)
            continue;
        std::error_code ec;
        if (!std::filesystem::equivalent(std::filesystem::path(path), executablePath_, ec))
            continue;
        MODULEINFO info{};
        if (GetModuleInformation(handle_, modules[i], &info, sizeof(info)))
        {
            const auto base = reinterpret_cast<std::uintptr_t>(info.lpBaseOfDll);
            ranges.push_back({base, base + info.SizeOfImage});
        }
    }
    return ranges;
}

} // namespace Arena::Cheat
