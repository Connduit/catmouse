#include "memory_detail.hpp"

#include "introspect.hpp"
#include "simulation.hpp"

#include <psapi.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace Arena
{
namespace
{

using memory_detail::ModuleRange;
using memory_detail::SimulationOffsets;

bool readMemory(HANDLE process, std::uintptr_t remoteAddress, void* dest, std::size_t size)
{
    if (size == 0)
        return true;
    SIZE_T done = 0;
    return ReadProcessMemory(process, reinterpret_cast<LPCVOID>(remoteAddress),
                             dest, size, &done) &&
           done == size;
}

bool writeMemory(HANDLE process, std::uintptr_t remoteAddress, const void* src, std::size_t size)
{
    if (size == 0)
        return true;
    SIZE_T done = 0;
    return WriteProcessMemory(process, reinterpret_cast<LPVOID>(remoteAddress),
                              src, size, &done) &&
           done == size;
}

std::vector<ModuleRange> moduleRanges(HANDLE process,
                                      const std::filesystem::path& expected)
{
    std::vector<HMODULE> modules(1024);
    DWORD needed = 0;
    std::vector<ModuleRange> ranges;
    if (!EnumProcessModules(process, modules.data(),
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
        const DWORD length = GetModuleFileNameExW(process, modules[i], path, 32768);
        if (length == 0)
            continue;
        std::error_code ec;
        if (!std::filesystem::equivalent(std::filesystem::path(path), expected, ec))
            continue;
        MODULEINFO info{};
        if (GetModuleInformation(process, modules[i], &info, sizeof(info)))
        {
            const auto base = reinterpret_cast<std::uintptr_t>(info.lpBaseOfDll);
            ranges.push_back({base, base + info.SizeOfImage});
        }
    }
    return ranges;
}

} // namespace

Memory::Memory()
    : impl_(std::make_unique<Impl>())
{
}
Memory::~Memory()
{
    detach();
}

bool Memory::attach(std::uint32_t pid,
                    const std::filesystem::path& executablePath)
{
    detach();
    if (pid == 0)
        return false;
    impl_->pid = pid;
    impl_->executablePath = executablePath;
    // Try read+write first; fall back to read-only if PROCESS_VM_WRITE is denied.
    impl_->handle = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_QUERY_INFORMATION,
                                FALSE, pid);
    if (impl_->handle)
    {
        impl_->writable = true;
    }
    else
    {
        impl_->handle = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
        impl_->writable = false;
    }
    if (!impl_->handle)
    {
        impl_->pid = 0;
        return false;
    }
    return true;
}

bool Memory::connect(std::uint32_t pid, const std::filesystem::path& executablePath)
{
    if (attached() && impl_->pid == pid && impl_->executablePath == executablePath)
    {
        return true;
    }
    return attach(pid, executablePath);
}

void Memory::detach()
{
    if (impl_->handle)
    {
        CloseHandle(impl_->handle);
    }
    impl_->handle = nullptr;
    impl_->pid = 0;
    impl_->executablePath.clear();
    impl_->anchorAddress = 0;
    impl_->simulationAddress = 0;
    impl_->offsetsReady = false;
    impl_->sequence = 0;
    impl_->writable = false;
}

bool Memory::attached() const
{
    return impl_->handle != nullptr && impl_->pid != 0;
}

bool Memory::writable() const
{
    return impl_->writable && attached();
}

MemoryReadResult Memory::refresh()
{
    MemoryReadResult result;
    if (!attached())
    {
        result.status = MEMORY_READ_STATUS::NOT_ATTACHED;
        return result;
    }
    const auto ranges = moduleRanges(impl_->handle, impl_->executablePath);
    auto readAt = [&](std::uintptr_t remoteAddress, void* dest, std::size_t size)
    {
        return readMemory(impl_->handle, remoteAddress, dest, size);
    };

    if (!impl_->offsetsReady)
    {
        Simulation sim;
        impl_->offsets.player = reinterpret_cast<std::uintptr_t>(&sim.player_) -
                                reinterpret_cast<std::uintptr_t>(&sim);
        impl_->offsets.weapon = reinterpret_cast<std::uintptr_t>(&sim.weapon_) -
                                reinterpret_cast<std::uintptr_t>(&sim);
        impl_->offsets.bots = reinterpret_cast<std::uintptr_t>(&sim.bots_) -
                              reinterpret_cast<std::uintptr_t>(&sim);
        impl_->offsets.hitIndicator = reinterpret_cast<std::uintptr_t>(&sim.hitIndicator_) -
                                      reinterpret_cast<std::uintptr_t>(&sim);
        impl_->offsetsReady = true;
    }

    if (impl_->anchorAddress == 0)
    {
        constexpr std::size_t scanChunk = 8192;
        constexpr std::size_t magicSize = sizeof(arenaLabStateMagic);
        std::vector<unsigned char> buffer(scanChunk);
        for (const auto& range : ranges)
        {
            for (std::uintptr_t addr = range.start; addr + magicSize <= range.end;
                 addr += scanChunk - magicSize + 1)
            {
                const std::size_t chunk =
                    (std::min)(scanChunk, static_cast<std::size_t>(range.end - addr));
                if (!readAt(addr, buffer.data(), chunk))
                    break;
                for (std::size_t i = 0; i + magicSize <= chunk; ++i)
                {
                    if (std::memcmp(buffer.data() + i, arenaLabStateMagic, magicSize) != 0)
                    {
                        continue;
                    }
                    ArenaLabStateAnchor probe{};
                    const std::uintptr_t candidate = addr + i;
                    // The signature also appears among the executable's constants.
                    // Only cache an anchor that points to readable simulation state.
                    unsigned char firstByte{};
                    if (readAt(candidate, &probe, sizeof(probe)) &&
                        probe.versionField == arenaLabStateVersion &&
                        probe.simulationAddress != 0 &&
                        readAt(probe.simulationAddress, &firstByte, sizeof(firstByte)))
                    {
                        impl_->anchorAddress = candidate;
                        break;
                    }
                }
                if (impl_->anchorAddress != 0)
                    break;
            }
            if (impl_->anchorAddress != 0)
                break;
        }
    }

    if (impl_->anchorAddress == 0)
    {
        result.status = MEMORY_READ_STATUS::ANCHOR_MISSING;
        return result;
    }

    ArenaLabStateAnchor anchor{};
    if (!readAt(impl_->anchorAddress, &anchor, sizeof(anchor)))
    {
        result.status = MEMORY_READ_STATUS::READ_FAILED;
        return result;
    }
    if (anchor.simulationAddress == 0)
    {
        impl_->simulationAddress = 0;
        result.status = MEMORY_READ_STATUS::SIMULATION_UNBOUND;
        return result;
    }
    if (anchor.versionField != arenaLabStateVersion)
    {
        result.status = MEMORY_READ_STATUS::READ_FAILED;
        return result;
    }
    impl_->simulationAddress = anchor.simulationAddress;

    const std::uintptr_t simBase = anchor.simulationAddress;
    const auto& off = impl_->offsets;

    Player player{};
    if (!readAt(simBase + off.player, &player, sizeof(player)))
    {
        result.status = MEMORY_READ_STATUS::READ_FAILED;
        return result;
    }
    Weapon weapon{};
    if (!readAt(simBase + off.weapon, &weapon, sizeof(weapon)))
    {
        result.status = MEMORY_READ_STATUS::READ_FAILED;
        return result;
    }
    std::array<Bot, 4> bots{};
    if (!readAt(simBase + off.bots, bots.data(), sizeof(bots)))
    {
        result.status = MEMORY_READ_STATUS::READ_FAILED;
        return result;
    }
    float hitIndicator = 0;
    if (!readAt(simBase + off.hitIndicator, &hitIndicator, sizeof(hitIndicator)))
    {
        result.status = MEMORY_READ_STATUS::READ_FAILED;
        return result;
    }

    const auto observedAt = SnapshotMetadata::Clock::now();
    const auto alive = std::count_if(bots.begin(), bots.end(),
                                     [](const Bot& bot)
                                     {
                                         return bot.life.alive();
                                     });
    result.snapshot = ArenaLabSnapshot{
        .player = {player.life.health, player.life.alive(), player.life.respawnTime,
                   player.position, player.velocity, player.yaw, player.pitch,
                   player.roll, hitIndicator},
        .weapon = {weapon.rounds, weapon.reserve, weapon.cooldown, weapon.reloadTime},
        .bots = {static_cast<int>(alive), static_cast<int>(bots.size())},
        .metadata = {observedAt, ++impl_->sequence},
    };

    result.status = MEMORY_READ_STATUS::OK;
    return result;
}

bool Memory::writePlayerHealth(int health)
{
    if (!writable() || impl_->simulationAddress == 0)
        return false;
    const std::uintptr_t addr = impl_->simulationAddress + impl_->offsets.player +
                                offsetof(Player, life) + offsetof(Vitality, health);
    return writeMemory(impl_->handle, addr, &health, sizeof(health));
}

bool Memory::writeWeaponRounds(int rounds)
{
    if (!writable() || impl_->simulationAddress == 0)
        return false;
    const std::uintptr_t addr = impl_->simulationAddress + impl_->offsets.weapon +
                                offsetof(Weapon, rounds);
    return writeMemory(impl_->handle, addr, &rounds, sizeof(rounds));
}

bool Memory::writeWeaponReserve(int reserve)
{
    if (!writable() || impl_->simulationAddress == 0)
        return false;
    const std::uintptr_t addr = impl_->simulationAddress + impl_->offsets.weapon +
                                offsetof(Weapon, reserve);
    return writeMemory(impl_->handle, addr, &reserve, sizeof(reserve));
}

bool Memory::writeWeaponReloadTime(float time)
{
    if (!writable() || impl_->simulationAddress == 0)
        return false;
    const std::uintptr_t addr = impl_->simulationAddress + impl_->offsets.weapon +
                                offsetof(Weapon, reloadTime);
    return writeMemory(impl_->handle, addr, &time, sizeof(time));
}

bool Memory::writeYawPitchRoll(float yaw, float pitch, float roll)
{
    if (!writable() || impl_->simulationAddress == 0)
    {
        return false;
    }
    const std::uintptr_t addr_yaw = impl_->simulationAddress + impl_->offsets.player + offsetof(Player, yaw);
    const std::uintptr_t addr_pitch = impl_->simulationAddress + impl_->offsets.player + offsetof(Player, pitch);
    const std::uintptr_t addr_roll = impl_->simulationAddress + impl_->offsets.player + offsetof(Player, roll);

    return writeMemory(impl_->handle, addr_yaw, &yaw, sizeof(yaw)) &&
           writeMemory(impl_->handle, addr_pitch, &pitch, sizeof(pitch)) &&
           writeMemory(impl_->handle, addr_roll, &roll, sizeof(roll));
}

} // namespace Arena
