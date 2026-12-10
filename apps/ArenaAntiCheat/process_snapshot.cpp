#include "runtime_checks.hpp"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#include <memory>

namespace Arena
{
namespace fs = std::filesystem;
namespace
{

constexpr std::size_t maxCodeBytes = 32 * 1024 * 1024;

std::optional<CodeSnapshot> sampleImage(std::uint32_t pid, const MODULEENTRY32W& module)
{
    const std::unique_ptr<void, decltype(&CloseHandle)> process(
        OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid), CloseHandle);
    if (!process)
    {
        return std::nullopt;
    }
    const auto base = reinterpret_cast<std::uintptr_t>(module.modBaseAddr);
    const auto limit = base + module.modBaseSize;
    CodeSnapshot regions;
    std::size_t total = 0;
    for (auto address = base; address < limit;)
    {
        MEMORY_BASIC_INFORMATION region{};
        if (!VirtualQueryEx(process.get(), reinterpret_cast<const void*>(address),
                            &region, sizeof(region)))
        {
            return std::nullopt;
        }
        const auto next = reinterpret_cast<std::uintptr_t>(region.BaseAddress) + region.RegionSize;
        if (next <= address)
        {
            return std::nullopt;
        }
        const auto protection = region.Protect & 0xff;
        if (region.State == MEM_COMMIT && region.Type == MEM_IMAGE &&
            reinterpret_cast<std::uintptr_t>(region.AllocationBase) == base &&
            !(region.Protect & PAGE_GUARD) &&
            (protection == PAGE_EXECUTE_READ || protection == PAGE_EXECUTE_READWRITE ||
             protection == PAGE_EXECUTE_WRITECOPY))
        {
            const auto size = (next < limit ? next : limit) - address;
            if (size > maxCodeBytes - total)
            {
                return std::nullopt;
            }
            total += size;
            auto& bytes = regions.emplace_back(address, std::vector<std::byte>(size)).second;
            SIZE_T read{};
            if (!ReadProcessMemory(process.get(), reinterpret_cast<const void*>(address),
                                   bytes.data(), bytes.size(), &read) ||
                read != bytes.size())
            {
                return std::nullopt;
            }
        }
        address = next;
    }
    if (regions.empty())
    {
        return std::nullopt;
    }
    return regions;
}

} // namespace

ModuleSet systemModuleRoots()
{
    wchar_t directory[MAX_PATH]{};
    const auto length = GetWindowsDirectoryW(directory, MAX_PATH);
    if (length > 0 && length < MAX_PATH)
    {
        return {fs::path(directory) / "System32", fs::path(directory) / "SysWOW64",
                fs::path(directory) / "WinSxS"};
    }
    return {};
}

ProcessSnapshot sampleProcess(std::uint32_t pid, const fs::path& executable,
                              bool modules, bool code)
{
    ProcessSnapshot result;
    if (!modules && !code)
    {
        return result;
    }
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snapshot == INVALID_HANDLE_VALUE)
    {
        return result;
    }
    const std::unique_ptr<void, decltype(&CloseHandle)> owner(snapshot, CloseHandle);
    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (Module32FirstW(snapshot, &entry))
    {
        ModuleSet paths;
        do
        {
            const fs::path path(entry.szExePath);
            if (modules)
            {
                paths.emplace(path);
            }
            std::error_code error;
            if (code && fs::equivalent(path, executable, error))
            {
                result.code = sampleImage(pid, entry);
            }
        } while (Module32NextW(snapshot, &entry));
        if (GetLastError() == ERROR_NO_MORE_FILES && modules)
        {
            result.modules = std::move(paths);
        }
    }
    return result;
}

} // namespace Arena
