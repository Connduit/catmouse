#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace Arena::Cheat
{

class ProcessManager;
struct ModuleRange;

class Memory
{
public:
    explicit Memory(const ProcessManager& process) : process_(process) {}

    bool read(std::uintptr_t address, void* destination, std::size_t size) const;
    bool write(std::uintptr_t address, const void* source, std::size_t size) const;
    std::uintptr_t findSignature(ModuleRange module, std::span<const std::uint8_t> pattern,
                                 std::string_view mask) const;
    std::optional<std::uintptr_t> resolveRelativeAddress(
        std::uintptr_t instruction, std::size_t displacementOffset) const;

private:
    const ProcessManager& process_;
};

} // namespace Arena::Cheat
