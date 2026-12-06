#include "anticheat/anticheat.h"

#include <ctime>
#include <fstream>
#include <numeric>

AntiCheat::AntiCheat() : monitor_(makeInputMonitor()) {}
AntiCheat::~AntiCheat() { stop(); }

void AntiCheat::start() {
    haveSpawn_ = false;
    reactionsMs_.clear();
    flags_.clear();
    monitor_->start();
}

void AntiCheat::stop() { monitor_->stop(); }

void AntiCheat::onSpawn(Clock::time_point t) {
    spawnTime_ = t;
    haveSpawn_ = true;
}

void AntiCheat::onClick(Clock::time_point t, int, int, bool hit) {
    if (!hit || !haveSpawn_) return;
    double ms = std::chrono::duration<double, std::milli>(t - spawnTime_).count();
    reactionsMs_.push_back(ms);
    if (ms < kMinReactionMs) flags_.push_back("reaction_too_fast: " + std::to_string(static_cast<int>(ms)) + "ms");
}

Report AntiCheat::report() {
    Report r;
    r.flags = flags_;
    r.injectionCheckActive = monitor_->supported();
    if (monitor_->injectedClicks()) r.flags.push_back("injected_clicks: " + std::to_string(monitor_->injectedClicks()));
    if (monitor_->injectedMoves()) r.flags.push_back("injected_mouse_moves: " + std::to_string(monitor_->injectedMoves()));
    if (!reactionsMs_.empty())
        r.avgReactionMs = std::accumulate(reactionsMs_.begin(), reactionsMs_.end(), 0.0) / static_cast<double>(reactionsMs_.size());
    r.suspicious = !r.flags.empty();

    std::ofstream log("anticheat_log.txt", std::ios::app);
    log << std::time(nullptr) << " verdict=" << (r.suspicious ? "SUSPICIOUS" : "CLEAN")
        << " avg_reaction=" << static_cast<int>(r.avgReactionMs) << "ms flags=" << r.flags.size();
    for (const auto& f : r.flags) log << " [" << f << "]";
    log << "\n";
    return r;
}
