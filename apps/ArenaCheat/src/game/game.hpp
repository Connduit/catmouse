#pragma once

#include "arena_game_state.hpp"
#include "memory/arena_game_layout.hpp"
#include "process/process_manager.hpp"
#include "memory/signature_config.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

namespace Arena
{
struct Bot;
}

namespace Arena::Cheat
{

BotStatistics summarizeBots(std::span<const ArenaGameBotMemory> bots);

class Game
{
public:
    Game() = default;
    explicit Game(const std::filesystem::path& applicationDirectory);

    TargetProcess scan() const;
    ObservationStatus observe(const TargetProcess& target);
    bool canWrite() const;

    bool attach(std::uint32_t pid, const std::filesystem::path& executablePath);
    bool connect(std::uint32_t pid, const std::filesystem::path& executablePath);
    void detach();
    bool attached() const;
    ObservationResult refresh();

    bool writePlayerHealth(int health) const;
    bool writeWeaponRounds(int rounds) const;
    bool writeWeaponReserve(int reserve) const;
    bool writeWeaponReloadTime(float time) const;
    bool writePlayerVelocity(Vec3 velocity) const;
    bool writeYawPitchRoll(float yaw, float pitch, float roll) const;
    const std::string& signaturePattern() const
    {
        return signature_.pattern;
    }
    std::size_t signatureDisplacementOffset() const
    {
        return signature_.displacementOffset;
    }
    bool setSignature(std::string_view pattern, std::size_t displacementOffset);
    bool saveSignature() const;
    void resetSignature();
    bool espEnabled() const
    {
        return signature_.espEnabled;
    }
    bool snaplinesEnabled() const
    {
        return signature_.snaplines;
    }
    float speedMultiplier() const
    {
        return signature_.speedMultiplier;
    }
    bool saveSettings(bool espEnabled, bool snaplines, float speedMultiplier);
    static int maximumHealth();
    static int magazineCapacity();
    static int defaultReserve();
    void update(std::optional<ArenaGameState> state);

    const std::optional<ArenaGameState>& state() const
    {
        return state_;
    }

    OBSERVATION_FRESHNESS freshnessAt(
        ObservationMetadata::Clock::time_point now = ObservationMetadata::Clock::now()) const;

private:
    void clearBinding();
    bool writeField(std::size_t offset, const void* value, std::size_t size) const;

    ProcessManager process_;
    std::uintptr_t worldAddress_{};
    std::uint64_t sequence_{};
    std::optional<ArenaGameState> state_;
    std::filesystem::path signaturePath_;
    SignatureConfig signature_;
};

} // namespace Arena::Cheat
