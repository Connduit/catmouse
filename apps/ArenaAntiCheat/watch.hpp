#pragma once

#include "arena_lab_monitor.hpp"
#include "behavior.hpp"
#include "integrity.hpp"
#include "runtime_checks.hpp"

#include <array>
#include <deque>
#include <filesystem>
#include <fstream>
#include <string>

namespace arena::anticheat
{

struct Event
{
    std::string title;
    bool warning;
};

enum Category
{
    executable,
    runtime,
    modules,
    health,
    ammunition,
    lifecycle,
    categoryCount
};

struct Check
{
    bool enabled{true};
    unsigned count{};
    arena::CheckState state{arena::CheckState::unavailable};
    std::string lastFinding;
    bool sampled{};
};

inline constexpr std::array names{"Executable integrity", "Runtime integrity", "Module integrity",
                                  "Health integrity", "Ammunition integrity", "Anti-cheat lifecycle"};

const char* describe(arena::Integrity integrity);
const char* describe(arena::CheckState state);

class Watch
{
public:
    explicit Watch(const std::filesystem::path& directory);
    void start(double now);
    void stop();
    void update(double now);
    void toggle(Category category);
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
    arena::TargetObservation target;
    arena::Integrity integrity{arena::Integrity::unchecked};
    std::deque<Event> events;
    std::array<Check, categoryCount> checks;
    bool behaviorEnabled{true};
    bool behaviorAvailable{};
    unsigned behavioralEvents{};
    arena::BehaviorSummary behaviorSummary;
    std::deque<Event> recentBehavior;

private:
    void resetBehavior();
    void updateBehavior();
    void resetTarget();
    void report(Category category, const arena::Finding& finding);
    void record(const char* category, const char* severity, std::string message,
                const std::filesystem::path& executable = {},
                const std::string& expected = {}, const std::string& observed = {});
    void publish(const char* state);

    std::ofstream log_;
    arena::ArenaLabMonitor monitor_;
    std::filesystem::path statusPath_;
    arena::BehaviorConfig behaviorConfig_;
    arena::BehaviorAnalyzer behavior_;
    bool completedBehaviorWindow_{};
    arena::RuntimeCheck runtime_;
    arena::ModuleCheck modules_;
    arena::ModuleSet trustedRoots_{arena::systemModuleRoots()};
    double nextPoll_{};
    bool heartbeatFailed_{};
};

} // namespace arena::anticheat
