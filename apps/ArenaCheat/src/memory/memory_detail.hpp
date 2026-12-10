#pragma once

#include "memory.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstddef>

namespace Arena
{
namespace memory_detail
{

struct ModuleRange
{
    std::uintptr_t start{};
    std::uintptr_t end{};
};

struct SimulationOffsets
{
    std::size_t player{};
    std::size_t weapon{};
    std::size_t bots{};
    std::size_t hitIndicator{};
};

} // namespace memory_detail

struct Memory::Impl
{
    HANDLE handle{};
    std::uint32_t pid{};
    std::filesystem::path executablePath;
    std::uintptr_t anchorAddress{};
    std::uintptr_t simulationAddress{};
    memory_detail::SimulationOffsets offsets{};
    std::uint64_t sequence{};
    bool offsetsReady{};
    bool writable{};
};

} // namespace Arena
