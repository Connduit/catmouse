#pragma once

#include "introspect.hpp"
#include "math.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>

namespace arena {

enum class MemoryReadStatus {
    notAttached,
    anchorMissing,
    simulationUnbound,
    readFailed,
    ok,
};

struct ArenaLabSnapshot {
    int playerHealth{};
    bool playerAlive{};
    float playerRespawnTime{};
    Vec3 playerPosition{};
    Vec3 playerVelocity{};
    float playerYaw{};
    float playerPitch{};
    float playerRoll{};
    int weaponRounds{};
    int weaponReserve{};
    float weaponCooldown{};
    float weaponReloadTime{};
    int botsAlive{};
    int botsTotal{};
    float hitIndicator{};
};

struct MemoryReadResult {
    MemoryReadStatus status{MemoryReadStatus::notAttached};
    ArenaLabSnapshot snapshot{};
};

// Cross-process memory reader/writer for ArenaLab. Locates the
// ArenaLabStateAnchor inside the ArenaLab image, then reads (and optionally
// writes) live Simulation fields by offset.
class ArenaLabMemoryReader {
public:
    ArenaLabMemoryReader();
    ~ArenaLabMemoryReader();
    ArenaLabMemoryReader(const ArenaLabMemoryReader&) = delete;
    ArenaLabMemoryReader& operator=(const ArenaLabMemoryReader&) = delete;

    bool attach(std::uint32_t pid, const std::filesystem::path& executablePath);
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

} // namespace arena
