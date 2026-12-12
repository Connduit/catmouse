#pragma once

#include "arena_game_monitor.hpp"
#include "behavior.hpp"
#include "integrity.hpp"
#include "runtime_checks.hpp"
#include "scoring.hpp"

#include <array>
#include <deque>
#include <filesystem>
#include <fstream>
#include <string>

namespace Arena::anticheat
{

struct Event
{
    std::string title;
    bool warning;
};

enum CATEGORY
{
    EXECUTABLE,
    RUNTIME,
    MODULES,
    HEALTH,
    AMMUNITION,
    LIFECYCLE,
    CATEGORY_COUNT
};

struct Check
{
    bool enabled{true};
    unsigned count{};
    Arena::CHECK_STATE state{Arena::CHECK_STATE::UNAVAILABLE};
    std::string lastFinding;
    bool sampled{};
};

inline constexpr std::array names{"Executable integrity", "Runtime integrity", "Module integrity",
                                  "Health integrity", "Ammunition integrity", "Anti-cheat lifecycle"};

const char* describe(Arena::INTEGRITY integrity);
const char* describe(Arena::CHECK_STATE state);

class Watch
{
public:
    explicit Watch(const std::filesystem::path& directory);
    void start(double now);
    void stop();
    void update(double now);
    void toggle(CATEGORY category);
    void toggleBehavior();
    const char* behaviorStatus() const;

    auto behaviorSamples() const
    {
        return behavior_.totalSamples();
    }
    bool logAvailable() const
    {
        return static_cast<bool>(log_);
    }

    bool active{};
    double started{};
    int violations{};
    Arena::TargetObservation target;
    Arena::INTEGRITY integrity{Arena::INTEGRITY::UNCHECKED};
    std::deque<Event> events;
    std::array<Check, CATEGORY_COUNT> checks;
    bool behaviorEnabled{true};
    bool behaviorAvailable{};
    unsigned behavioralEvents{};
    Arena::BehaviorSummary behaviorSummary;
    std::deque<Event> recentBehavior;
    ScoreSnapshot score() const
    {
        return scorer_.current();
    }

private:
    void resetBehavior();
    void updateBehavior();
    void resetTarget();
    void report(CATEGORY category, const Arena::Finding& finding);
    void record(const char* category, const char* severity, std::string message,
                const std::filesystem::path& executable = {},
                const std::string& expected = {}, const std::string& observed = {});
    void publish(const char* state);

    std::ofstream log_;
    Arena::ArenaGameMonitor monitor_;
    std::filesystem::path statusPath_;
    Arena::BehaviorConfig behaviorConfig_;
    Arena::BehaviorAnalyzer behavior_;
    bool completedBehaviorWindow_{};
    Arena::RuntimeCheck runtime_;
    Arena::ModuleCheck modules_;
    Arena::ModuleSet trustedRoots_{Arena::systemModuleRoots()};
    double nextPoll_{};
    bool heartbeatFailed_{};
    std::optional<long long> lastTelemetryTimestamp_;
    EvidenceScorer scorer_;
};

} // namespace Arena::anticheat
