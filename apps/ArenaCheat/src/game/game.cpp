#include "game.hpp"

#include "memory/arena_game_layout.hpp"
#include "memory/memory.hpp"

#include <algorithm>
#include <cstring>
#include <type_traits>
#include <utility>
#include <vector>

std::size_t Arena::Memory::hitIndicatorOffset(const Simulation& layout)
{
    return reinterpret_cast<std::uintptr_t>(&layout.hitIndicator_) -
           reinterpret_cast<std::uintptr_t>(&layout);
}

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
    BotStatistics results;
    results.total = static_cast<int>(bots.size());
    results.states.reserve(bots.size());
    for (const auto& bot : bots)
    {
        const bool alive = bot.life.health > 0;
        results.alive += alive ? 1 : 0;
        results.states.push_back({
            .alive = alive,
            .position = {bot.position.x, bot.position.y, bot.position.z},
        });
    }
    return results;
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
    anchorAddress_ = 0;
    worldAddress_ = 0;
    sequence_ = 0;
    snapshot_.reset();
}

void Game::update(std::optional<ArenaGameState> snapshot)
{
    snapshot_ = std::move(snapshot);
}

OBSERVATION_FRESHNESS Game::freshnessAt(ObservationMetadata::Clock::time_point now) const
{
    return snapshot_ ? snapshot_->metadata.freshnessAt(now) : OBSERVATION_FRESHNESS::UNAVAILABLE;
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

    if (anchorAddress_ == 0)
    {
        constexpr std::size_t scanChunk = 8192;
        constexpr std::size_t magicSize = sizeof(arenaGameStateMagic);
        std::vector<unsigned char> buffer(scanChunk);
        for (const auto& range : process_.moduleRanges())
        {
            for (std::uintptr_t addr = range.start; addr + magicSize <= range.end;
                 addr += scanChunk - magicSize + 1)
            {
                const std::size_t chunk =
                    (std::min)(scanChunk, static_cast<std::size_t>(range.end - addr));
                if (!readAt(addr, buffer.data(), chunk))
                    break;
                for (std::size_t i = 0; i + magicSize <= chunk; ++i)
                {
                    if (std::memcmp(buffer.data() + i, arenaGameStateMagic, magicSize) != 0)
                    {
                        continue;
                    }
                    ArenaGameStateAnchor probe{};
                    const std::uintptr_t candidate = addr + i;
                    // The signature also appears among the executable's constants.
                    // Only cache an anchor that points to readable simulation state.
                    unsigned char firstByte{};
                    if (readAt(candidate, &probe, sizeof(probe)) &&
                        probe.versionField == arenaGameStateVersion &&
                        probe.simulationAddress != 0 &&
                        readAt(probe.simulationAddress, &firstByte, sizeof(firstByte)))
                    {
                        anchorAddress_ = candidate;
                        break;
                    }
                }
                if (anchorAddress_ != 0)
                    break;
            }
            if (anchorAddress_ != 0)
                break;
        }
    }

    if (anchorAddress_ == 0)
    {
        result.status = ObservationStatus::ANCHOR_MISSING;
        return result;
    }

    ArenaGameStateAnchor anchor{};
    if (!readAt(anchorAddress_, &anchor, sizeof(anchor)))
    {
        result.status = ObservationStatus::READ_FAILED;
        return result;
    }
    if (anchor.simulationAddress == 0)
    {
        worldAddress_ = 0;
        result.status = ObservationStatus::SIMULATION_UNBOUND;
        return result;
    }
    if (anchor.versionField != arenaGameStateVersion)
    {
        result.status = ObservationStatus::READ_FAILED;
        return result;
    }
    worldAddress_ = anchor.simulationAddress;

    const std::uintptr_t simBase = anchor.simulationAddress;
    const auto& offsets = layout();

    Player player{};
    if (!readAt(simBase + offsets.player, &player, sizeof(player)))
    {
        result.status = ObservationStatus::READ_FAILED;
        return result;
    }
    Weapon weapon{};
    if (!readAt(simBase + offsets.weapon, &weapon, sizeof(weapon)))
    {
        result.status = ObservationStatus::READ_FAILED;
        return result;
    }
    std::remove_cvref_t<decltype(std::declval<const Simulation&>().bots())> bots{};
    if (!readAt(simBase + offsets.bots, bots.data(), sizeof(bots)))
    {
        result.status = ObservationStatus::READ_FAILED;
        return result;
    }
    float hitIndicator = 0;
    if (!readAt(simBase + offsets.hitIndicator, &hitIndicator, sizeof(hitIndicator)))
    {
        result.status = ObservationStatus::READ_FAILED;
        return result;
    }

    const auto observedAt = ObservationMetadata::Clock::now();
    result.state = ArenaGameState{
        .player = {player.life.health, player.life.alive(), player.life.respawnTime,
                   player.position, player.velocity, player.yaw, player.pitch,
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
    static const auto offset = layout().player +
                               offsetof(Player, life) + offsetof(Vitality, health);
    return writeField(offset, &health, sizeof(health));
}

bool Game::writeWeaponRounds(int rounds) const
{
    static const auto offset = layout().weapon + offsetof(Weapon, rounds);
    return writeField(offset, &rounds, sizeof(rounds));
}

bool Game::writeWeaponReserve(int reserve) const
{
    static const auto offset = layout().weapon + offsetof(Weapon, reserve);
    return writeField(offset, &reserve, sizeof(reserve));
}

bool Game::writeWeaponReloadTime(float time) const
{
    static const auto offset = layout().weapon + offsetof(Weapon, reloadTime);
    return writeField(offset, &time, sizeof(time));
}

bool Game::writeYawPitchRoll(float yaw, float pitch, float roll) const
{
    static const auto offset = layout().player;
    return writeField(offset + offsetof(Player, yaw), &yaw, sizeof(yaw)) &&
           writeField(offset + offsetof(Player, pitch), &pitch, sizeof(pitch)) &&
           writeField(offset + offsetof(Player, roll), &roll, sizeof(roll));
}

int Game::maximumHealth()
{
    return Vitality{}.health;
}

int Game::magazineCapacity()
{
    return Weapon::capacity;
}

int Game::defaultReserve()
{
    return Weapon{}.reserve;
}

} // namespace Arena::Cheat
