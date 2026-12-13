#include "game.hpp"

#include "memory/arena_game_layout.hpp"
#include "memory/memory.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>

namespace Arena::Cheat
{

namespace
{

std::uintptr_t findArenaGameState(const ProcessManager& process, const Memory& memory,
                                  const SignatureConfig& signature)
{
    if (!signature.valid())
        return 0;

    for (const auto& module : process.moduleRanges())
    {
        const auto match = memory.findSignature(module, signature.bytes, signature.mask);
        if (match == 0)
        {
            continue;
        }

        const auto pointerAddress = 
            memory.resolveRelativeAddress(match, signature.displacementOffset);
        if (!pointerAddress)
        {
            return 0;
        }

        std::uintptr_t stateAddress{};
        if (memory.read(*pointerAddress, &stateAddress, sizeof(stateAddress)))
        {
            return stateAddress;
        }
    }
    return 0;
}

} // namespace

BotStatistics summarizeBots(std::span<const ArenaGameBotMemory> bots)
{
    BotStatistics result;
    result.total = static_cast<int>(bots.size());
    result.states.reserve(bots.size());
    for (const auto& bot : bots)
    {
        const bool alive = bot.life.health > 0;
        result.alive += alive ? 1 : 0;
        result.states.push_back({
            .alive = alive,
            .position = {bot.position.x, bot.position.y, bot.position.z},
        });
    }
    return result;
}

Game::Game(const std::filesystem::path& applicationDirectory)
    : process_(applicationDirectory, L"ArenaGame.exe"),
      signaturePath_(applicationDirectory / "ArenaCheat.cfg"),
      signature_(SignatureConfig::load(signaturePath_))
{
}

TargetProcess Game::scan() const
{
    return process_.scan();
}

ObservationStatus Game::observe(const TargetProcess& target)
{
    ObservationResult result;
    if (target.status == TARGET_STATUS::DETECTED && connect(target.pid, target.executable))
        result = refresh();
    else if (target.status == TARGET_STATUS::NOT_RUNNING)
        detach();

    update(std::move(result.state));
    return result.status;
}

bool Game::canWrite() const
{
    return process_.writable() && freshnessAt() == OBSERVATION_FRESHNESS::VALID;
}

bool Game::attach(std::uint32_t pid, const std::filesystem::path& executablePath)
{
    clearBinding();
    return process_.attach(pid, executablePath);
}

bool Game::connect(std::uint32_t pid, const std::filesystem::path& executablePath)
{
    return process_.matches(pid, executablePath) || attach(pid, executablePath);
}

void Game::detach()
{
    process_.detach();
    clearBinding();
}

bool Game::attached() const
{
    return process_.attached();
}

bool Game::setSignature(std::string_view pattern, std::size_t displacementOffset)
{
    SignatureConfig candidate = signature_;
    candidate.displacementOffset = displacementOffset;
    if (!candidate.parsePattern(pattern))
    {
        return false;
    }

    signature_ = std::move(candidate);
    worldAddress_ = 0;
    state_.reset();
    return true;
}

bool Game::saveSignature() const
{
    return signature_.save(signaturePath_);
}

void Game::resetSignature()
{
    signature_ = SignatureConfig{};
    signature_.parsePattern(signature_.pattern);
    worldAddress_ = 0;
    state_.reset();
}

bool Game::saveSettings(bool espEnabled, bool snaplines, float speedMultiplier)
{
    signature_.espEnabled = espEnabled;
    signature_.snaplines = snaplines;
    signature_.speedMultiplier = speedMultiplier;
    return signature_.save(signaturePath_);
}

void Game::clearBinding()
{
    worldAddress_ = 0;
    sequence_ = 0;
    state_.reset();
}

void Game::update(std::optional<ArenaGameState> state)
{
    state_ = std::move(state);
}

OBSERVATION_FRESHNESS Game::freshnessAt(ObservationMetadata::Clock::time_point now) const
{
    return state_ ? state_->metadata.freshnessAt(now) : OBSERVATION_FRESHNESS::UNAVAILABLE;
}

ObservationResult Game::refresh()
{
    ObservationResult result;
    if (!attached())
        return result;

    const Memory memory(process_);
    const auto readAt = [&](std::uintptr_t address, void* destination, std::size_t size)
    {
        return memory.read(address, destination, size);
    };

    if (worldAddress_ == 0)
    {
        worldAddress_ = findArenaGameState(process_, memory, signature_);
    }

    if (worldAddress_ == 0)
    {
        result.status = ObservationStatus::STATE_NOT_FOUND;
        return result;
    }

    const std::uintptr_t worldBase = worldAddress_;
    const auto& offsets = arenaGameOffsets();

    ArenaGamePlayerMemory player{};
    if (!readAt(worldBase + offsets.player, &player, sizeof(player)))
    {
        result.status = ObservationStatus::READ_FAILED;
        return result;
    }
    ArenaGameWeaponMemory weapon{};
    if (!readAt(worldBase + offsets.weapon, &weapon, sizeof(weapon)))
    {
        result.status = ObservationStatus::READ_FAILED;
        return result;
    }
    std::array<ArenaGameBotMemory, 4> bots{};
    if (!readAt(worldBase + offsets.bots, bots.data(), sizeof(bots)))
    {
        result.status = ObservationStatus::READ_FAILED;
        return result;
    }
    float hitIndicator = 0;
    if (!readAt(worldBase + offsets.hitIndicator, &hitIndicator, sizeof(hitIndicator)))
    {
        result.status = ObservationStatus::READ_FAILED;
        return result;
    }

    const auto observedAt = ObservationMetadata::Clock::now();
    result.state = ArenaGameState{
        .player = {player.life.health, player.life.health > 0, player.life.respawnTime,
                   {player.position.x, player.position.y, player.position.z}, 
                   {player.velocity.x, player.velocity.y, player.velocity.z}, 
                   player.yaw, player.pitch,
                   player.roll, hitIndicator},
        .weapon = {weapon.rounds, weapon.reserve, weapon.cooldown, weapon.reloadTime},
        .bots = summarizeBots(bots),
        .metadata = {observedAt, ++sequence_},
    };

    result.status = ObservationStatus::OK;
    return result;
}

bool Game::writeField(std::size_t offset, const void* value, std::size_t size) const
{
    return process_.writable() && worldAddress_ != 0 &&
           Memory(process_).write(worldAddress_ + offset, value, size);
}

bool Game::writePlayerHealth(int health) const
{
    static const auto offset = arenaGameOffsets().player +
                               offsetof(ArenaGamePlayerMemory, life) + 
                               offsetof(ArenaGameVitalityMemory, health);
    return writeField(offset, &health, sizeof(health));
}

bool Game::writeWeaponRounds(int rounds) const
{
    static const auto offset = arenaGameOffsets().weapon + 
                               offsetof(ArenaGameWeaponMemory, rounds);
    return writeField(offset, &rounds, sizeof(rounds));
}

bool Game::writeWeaponReserve(int reserve) const
{
    static const auto offset = arenaGameOffsets().weapon + 
                               offsetof(ArenaGameWeaponMemory, reserve);
    return writeField(offset, &reserve, sizeof(reserve));
}

bool Game::writeWeaponReloadTime(float time) const
{
    static const auto offset = arenaGameOffsets().weapon + 
                               offsetof(ArenaGameWeaponMemory, reloadTime);
    return writeField(offset, &time, sizeof(time));
}

bool Game::writePlayerVelocity(Vec3 velocity) const
{
    static const auto offset = arenaGameOffsets().player + 
                               offsetof(ArenaGamePlayerMemory, velocity);
    const ArenaGameVec3Memory remoteVelocity{velocity.x, velocity.y, velocity.z};
    return writeField(offset, &remoteVelocity, sizeof(remoteVelocity));
}

bool Game::writeYawPitchRoll(float yaw, float pitch, float roll) const
{
    static const auto offset = arenaGameOffsets().player;
    return writeField(offset + offsetof(ArenaGamePlayerMemory, yaw), &yaw, sizeof(yaw)) &&
           writeField(offset + offsetof(ArenaGamePlayerMemory, pitch), &pitch, sizeof(pitch)) &&
           writeField(offset + offsetof(ArenaGamePlayerMemory, roll), &roll, sizeof(roll));
}

int Game::maximumHealth()
{
    return ArenaGameVitalityMemory{}.health;
}

int Game::magazineCapacity()
{
    return 12;
    //return Weapon::capacity;
}

int Game::defaultReserve()
{
    return ArenaGameWeaponMemory{}.reserve;
}

} // namespace Arena::Cheat
