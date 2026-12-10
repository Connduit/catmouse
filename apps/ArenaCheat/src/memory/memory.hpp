#pragma once

#include "memory_read_result.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>

namespace Arena
{

// Cross-process memory reader/writer for ArenaLab. Locates the
// ArenaLabStateAnchor inside the ArenaLab image, then reads (and optionally
// writes) live Simulation fields by offset.
class Memory
{
public:
    Memory();
    ~Memory();
    Memory(const Memory&) = delete;
    Memory& operator=(const Memory&) = delete;

    bool attach(std::uint32_t pid, const std::filesystem::path& executablePath);
    // Keep the current attachment when the PID and executable still match.
    bool connect(std::uint32_t pid, const std::filesystem::path& executablePath);
    void detach();
    bool attached() const;
    // True if the process handle was opened with write access.
    bool writable() const;

    MemoryReadResult refresh();

    // Write methods. Require attach() with write access and a prior successful
    // refresh() that located the anchor and simulation address.
    bool writePlayerHealth(int health);
    bool writeWeaponRounds(int rounds);
    bool writeWeaponReserve(int reserve);
    bool writeWeaponReloadTime(float time);
    bool writeYawPitchRoll(float yaw, float pitch, float roll);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace Arena
