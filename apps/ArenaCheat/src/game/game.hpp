#pragma once

#include "arena_game_snapshot.hpp"
#include "process/process_manager.hpp"

#include <cstddef>
#include <optional>
#include <span>

namespace Arena
{
struct Bot;
}

namespace Arena::Cheat
{

BotStatistics summarizeBots(std::span<const Bot> bots);

class Game
{
public:
    Game() = default;
    explicit Game(const std::filesystem::path& applicationDirectory);

    TargetProcess scan() const;
    SnapshotStatus observe(const TargetProcess& target);
    bool canWrite() const;

    bool attach(std::uint32_t pid, const std::filesystem::path& executablePath);
    bool connect(std::uint32_t pid, const std::filesystem::path& executablePath);
    void detach();
    bool attached() const;
    SnapshotResult refresh();

    bool writePlayerHealth(int health) const;
    bool writeWeaponRounds(int rounds) const;
    bool writeWeaponReserve(int reserve) const;
    bool writeWeaponReloadTime(float time) const;
    bool writeYawPitchRoll(float yaw, float pitch, float roll) const;
    static int maximumHealth();
    static int magazineCapacity();
    static int defaultReserve();
    void update(std::optional<ArenaGameSnapshot> snapshot);

    const std::optional<ArenaGameState>& state() const
    {
        return snapshot_;
    }

    const std::optional<ArenaGameSnapshot>& snapshot() const
    {
        return state();
    }

    OBSERVATION_FRESHNESS freshnessAt(
        SnapshotMetadata::Clock::time_point now = SnapshotMetadata::Clock::now()) const;

private:
    struct SimulationOffsets;
    static const SimulationOffsets& layout();

    void clearBinding();
    bool writeField(std::size_t offset, const void* value, std::size_t size) const;

    ProcessManager process_;
    std::uintptr_t anchorAddress_{};
    std::uintptr_t simulationAddress_{};
    std::uint64_t sequence_{};
    std::optional<ArenaGameSnapshot> snapshot_;
};

} // namespace Arena::Cheat

namespace Arena
{

class Simulation;

// Compatibility for callers of the original ArenaGame reader interface.
class Memory : public Cheat::Game
{
    friend class Cheat::Game;
    static std::size_t hitIndicatorOffset(const Simulation& layout);
};

} // namespace Arena
