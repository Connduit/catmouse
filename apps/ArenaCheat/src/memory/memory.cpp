#include "memory.hpp"

#include "process/process_manager.hpp"

#include <algorithm>
#include <cstring>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace Arena::Cheat
{

bool Memory::read(std::uintptr_t remoteAddress, void* dest, std::size_t size) const
{
    if (size == 0)
    {
        return true;
    }
    SIZE_T done = 0;
    return ReadProcessMemory(process_.handle_, reinterpret_cast<LPCVOID>(remoteAddress),
                             dest, size, &done) &&
           done == size;
}

bool Memory::write(std::uintptr_t remoteAddress, const void* src, std::size_t size) const
{
    if (size == 0)
    {
        return true;
    }
    SIZE_T done = 0;
    return WriteProcessMemory(process_.handle_, reinterpret_cast<LPVOID>(remoteAddress),
                              src, size, &done) &&
           done == size;
}

// TODO: Reject invalid mask characters and scan in bounded chunks so an unreadable
// page doesn't hide matches elsewhere. Preserve matches across readable chunk boundaries.
std::uintptr_t Memory::findSignature(ModuleRange module,
                                     std::span<const std::uint8_t> pattern,
                                     std::string_view mask) const
{
    if (pattern.empty() || pattern.size() != mask.size() ||
        module.end <= module.start || 
        module.end - module.start < pattern.size())
    {
        return 0;
    }

    const auto size = static_cast<std::size_t>(module.end - module.start);
    std::vector<std::uint8_t> image(size);
    if (!read(module.start, image.data(), image.size()))
    {
        return 0;
    }

    for (std::size_t i = 0; i + pattern.size() <= image.size(); ++i)
    {
        bool match = true;
        for (std::size_t j = 0; j < pattern.size(); ++j)
        {
            if (mask[j] == 'x' && image[i + j] != pattern[j])
            {
                match = false;
                break;
            }
        }
        if (match)
        {
            return module.start + i;
        }
    }
    return 0;
}

// TODO: Reject null instructions and check for overflow and underflow when
// computing the displacement address, next instruction, and final address.
std::optional<std::uintptr_t> Memory::resolveRelativeAddress(
    std::uintptr_t instruction, std::size_t displacementOffset) const
{
    std::int32_t displacement{};
    const auto displacementAddress = instruction + displacementOffset;
    if (!read(displacementAddress, &displacement, sizeof(displacement)))
    {
        return std::nullopt;
    }

    const auto nextInstruction = displacementAddress + sizeof(displacement);
    return static_cast<std::uintptr_t>(
        static_cast<std::intptr_t>(nextInstruction) + displacement);
}

} // namespace Arena::Cheat
