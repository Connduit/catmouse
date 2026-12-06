// Anti-cheat, VERSION 1 (deliberately basic).
//   1. Input provenance: platform InputMonitor counts software-injected mouse events.
//   2. Reaction floor:   hits faster than a human can react are flagged.
// The game only uses onSpawn / onClick / report, so later versions can replace this
// without touching the game.
#pragma once
#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "anticheat/input_monitor.h"

using Clock = std::chrono::steady_clock;

struct Report {
    bool suspicious = false;
    bool injectionCheckActive = false;  // false on platforms without an InputMonitor backend
    std::vector<std::string> flags;
    double avgReactionMs = 0;
};

class AntiCheat {
public:
    AntiCheat();
    ~AntiCheat();
    void start();  // resets all state and starts the input monitor
    void stop();
    void onSpawn(Clock::time_point t);
    void onClick(Clock::time_point t, int x, int y, bool hit);
    Report report();  // also appends one line to anticheat_log.txt

    static constexpr double kMinReactionMs = 120.0;

private:
    std::unique_ptr<InputMonitor> monitor_;
    Clock::time_point spawnTime_{};
    bool haveSpawn_ = false;
    std::vector<double> reactionsMs_;
    std::vector<std::string> flags_;
};
