#include "memory.hpp"

#include "process/process_manager.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace Arena::Cheat
{

bool Memory::read(std::uintptr_t remoteAddress, void* dest, std::size_t size) const
{
    if (size == 0)
        return true;
    SIZE_T done = 0;
    return ReadProcessMemory(process_.handle_, reinterpret_cast<LPCVOID>(remoteAddress),
                             dest, size, &done) &&
           done == size;
}

bool Memory::write(std::uintptr_t remoteAddress, const void* src, std::size_t size) const
{
    if (size == 0)
        return true;
    SIZE_T done = 0;
    return WriteProcessMemory(process_.handle_, reinterpret_cast<LPVOID>(remoteAddress),
                              src, size, &done) &&
           done == size;
}

} // namespace Arena::Cheat
