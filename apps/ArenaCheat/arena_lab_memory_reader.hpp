#pragma once

#include "introspect.hpp"
#include "math.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>

namespace arena {

enum class MemoryReadStatus {
    notAttached,         // no process opened
    anchorMissing,       // anchor magic not found in the module image
    simulationUnbound,   // anchor found but simulationAddress is 0
    readFailed,          // reading remote memory failed
    ok,                  // snapshot populated
};

struct ArenaLabSnapshot {
    int playerHealth{};
    bool playerAlive{};
    float playerRespawnTime{};
    Vec3 playerPosition{};
    Vec3 playerVelocity{};
    float playerYaw{};
    float playerPitch{};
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

// Cross-process memory reader for ArenaLab. Locates the ArenaLabStateAnchor
// inside the ArenaLab image, then reads live Simulation fields by offset.
//
// The reader is read-only. It never writes to the target process.
class ArenaLabMemoryReader {
public:
    ArenaLabMemoryReader();
    ~ArenaLabMemoryReader();
    ArenaLabMemoryReader(const ArenaLabMemoryReader&) = delete;
    ArenaLabMemoryReader& operator=(const ArenaLabMemoryReader&) = delete;

    // Attach to a running ArenaLab process. executablePath is the resolved path
    // to the ArenaLab binary in that process; only segments belonging to that
    // image are scanned for the anchor. Returns false if the process could not
    // be opened for read access.
    bool attach(std::uint32_t pid, const std::filesystem::path& executablePath);

    void detach();
    bool attached() const;

    // Re-read the anchor and snapshot the live Simulation state. The result
    // status describes why a snapshot could not be produced when it could not.
    MemoryReadResult refresh();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace arena
