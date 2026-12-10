#pragma once

#include <cstddef>
#include <cstdint>

namespace Arena::Cheat
{

class ProcessManager;

class Memory
{
public:
    explicit Memory(const ProcessManager& process) : process_(process) {}

    bool read(std::uintptr_t address, void* destination, std::size_t size) const;
    bool write(std::uintptr_t address, const void* source, std::size_t size) const;

private:
    const ProcessManager& process_;
};

} // namespace Arena::Cheat
