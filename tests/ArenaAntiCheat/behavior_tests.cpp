#include "behavior.hpp"

#include <cstdlib>
#include <iostream>
#include <numbers>

namespace
{

using namespace Arena;
constexpr auto radians = std::numbers::pi / 180;

void expect(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

AimTarget target(double yaw)
{
    return {{static_cast<float>(10 * std::sin(yaw * radians)), 0,
             static_cast<float>(-10 * std::cos(yaw * radians))},
            true};
}

AimFrame frame(std::uint64_t sequence, double time, double dt, double yaw)
{
    AimFrame sample;
    sample.sequence = sequence;
    sample.time = time;
    sample.frameTime = dt;
    sample.yaw = static_cast<float>(std::remainder(yaw * radians, 2 * std::numbers::pi));
    sample.continuous = true;
    return sample;
}

} // namespace

int main()
{
    BehaviorConfig config;
    config.windowSeconds = 30;
    config.minSamples = 10;
    BehaviorAnalyzer wrapping(config);
    wrapping.ingest(frame(1, 0.01, 0.01, 179));
    wrapping.ingest(frame(2, 0.03, 0.02, 181));
    wrapping.ingest(frame(3, 0.04, 0.01, 182));
    expect(std::abs(wrapping.current().stats.meanSpeed - 100) < 0.01 &&
               wrapping.current().stats.peakAcceleration < 0.1,
           "Yaw wrap and variable frame time");
    wrapping.ingest(frame(3, 0.04, 0.01, 182));
    expect(wrapping.totalSamples() == 3, "Repeated snapshot must not count twice");
    wrapping.ingest(frame(4, 0.04, 0.01, 185));
    wrapping.ingest(frame(5, 0.02, 0.01, 189));
    expect(wrapping.totalSamples() == 3 && wrapping.current().stats.samples == 0,
           "Reject repeated and backwards timestamps");
    wrapping.ingest(frame(6, 0.05, 0.01, 190));
    wrapping.ingest(frame(8, 0.08, 0.01, -120));
    expect(wrapping.current().stats.peakSpeed == 0, "Sequence gaps break motion");
    wrapping.ingest(frame(9, 0.43, 0.35, 80));
    expect(wrapping.current().stats.peakSpeed == 0, "Long frame breaks motion");
    wrapping.disconnect();
    expect(wrapping.current().status == BEHAVIOR_STATUS::INSUFFICIENT, "Telemetry loss clears the window");

    BehaviorAnalyzer ordinary(config);
    for (unsigned i = 1; i <= 500; ++i)
    {
        auto sample = frame(i, i * 0.01, 0.01, 5 + 4 * std::sin(i * 0.04) + 0.35 * (static_cast<int>(i % 3) - 1));
        sample.enemies[0] = target(0);
        sample.mouseX = 0.3f;
        sample.shots = i % 20 == 0;
        sample.hits = i % 60 == 0;
        ordinary.ingest(sample);
    }
    expect(ordinary.current().status == BEHAVIOR_STATUS::NORMAL &&
               ordinary.current().stats.shots == 25 && ordinary.current().stats.hits == 8 &&
               ordinary.current().stats.mousePixels > 0,
           "Noisy ordinary movement and moderate accuracy");

    BehaviorAnalyzer flick(config);
    for (unsigned i = 1; i <= 30; ++i)
    {
        auto sample = frame(i, i * 0.01, 0.01, i < 15 ? -25 : 0);
        sample.enemies[0] = target(0);
        sample.shots = sample.hits = i == 15;
        flick.ingest(sample);
    }
    expect(flick.current().status == BEHAVIOR_STATUS::INSUFFICIENT &&
               flick.current().stats.acquisitions == 1 && flick.current().stats.peakSpeed > 2000 &&
               flick.current().stats.peakAcceleration > 10000,
           "A single abrupt flick is measured without flagging");
    auto respawn = frame(31, 0.31, 0.01, 150);
    respawn.continuous = false;
    flick.ingest(respawn);
    expect(flick.current().stats.peakSpeed < 3000, "Respawn is excluded from kinematics");

    BehaviorAnalyzer tracking(config);
    for (unsigned i = 1; i <= 250; ++i)
    {
        auto sample = frame(i, i * 0.01, 0.01, i * 0.15);
        sample.enemies[0] = target(i * 0.15);
        tracking.ingest(sample);
    }
    expect(tracking.current().status == BEHAVIOR_STATUS::NORMAL &&
               tracking.current().score == 30 && tracking.current().stats.trackingRatio > .99,
           "Smooth tracking is measured and insufficient by itself to flag");

    BehaviorAnalyzer switches(config);
    for (unsigned i = 1; i <= 100; ++i)
    {
        const bool second = (i / 5) % 2 != 0;
        auto sample = frame(i, i * 0.01, 0.01, second ? 20 : -20);
        sample.enemies[0] = target(-20);
        sample.enemies[1] = target(20);
        sample.shots = sample.hits = i % 5 == 0;
        switches.ingest(sample);
    }
    const auto score = switches.current();
    expect(score.status == BEHAVIOR_STATUS::SUSPICIOUS && score.score == 70 &&
               score.stats.switches >= 3 && score.stats.meanDirectness > .99 &&
               score.observations.size() == 3,
           "Repeated fast switches and high accuracy aggregate");

    BehaviorAnalyzer timed(BehaviorConfig{.windowSeconds = 0.03, .minSamples = 10});
    bool completed = false;
    for (unsigned i = 1; i <= 6; ++i)
    {
        if (const auto summary = timed.ingest(frame(i, i * 0.01, 0.01, i)))
        {
            completed |= summary->status == BEHAVIOR_STATUS::INSUFFICIENT;
        }
    }
    expect(completed, "Timed window completes with insufficient evidence");

    const std::filesystem::path aimPath("test-behavior.aim");
    const std::filesystem::path configPath("test-behavior.conf");
    std::filesystem::remove(aimPath);
    expect(!readAimFrames(aimPath), "Missing telemetry");
    auto sample = frame(1, 0.01, 0.01, 0);
    sample.enemies[0] = target(20);
    sample.eyeHeight = 1.55f;
    sample.roll = 0.125f;
    expect(publishAimFrames(aimPath, {sample}), "Publish aim telemetry");
    const auto decoded = readAimFrames(aimPath);
    expect(decoded && decoded->front().enemies[0].visible &&
               decoded->front().eyeHeight == sample.eyeHeight && decoded->front().roll == sample.roll,
           "Aim telemetry round trip");
    std::ofstream(aimPath) << "arena-aim-v1 " << unixMilliseconds() << " 1\n"
                           << "1 1 0.01 0 0 0 1.55 0 0 0 0 0 0 1"
                           << " 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n";
    const auto legacy = readAimFrames(aimPath);
    expect(legacy && legacy->front().roll == 0.0f, "Legacy telemetry defaults to zero roll");
    std::ofstream(aimPath) << "arena-aim-v1 " << unixMilliseconds() - 3000 << " 1\n";
    expect(!readAimFrames(aimPath), "Stale telemetry");
    std::ofstream(aimPath) << "arena-aim-v1 " << unixMilliseconds() << " 1\ninvalid\n";
    expect(!readAimFrames(aimPath), "Corrupt telemetry");
    std::ofstream(configPath) << "windowSeconds 5\nminShots 8\n";
    const auto settings = loadBehaviorConfig(configPath);
    expect(settings && settings->windowSeconds == 5 && settings->minShots == 8,
           "Research settings are configurable");
    std::ofstream(configPath) << "lockDegrees 35\n";
    expect(!loadBehaviorConfig(configPath), "Reject invalid research parameters");
    std::filesystem::remove(aimPath);
    std::filesystem::remove(configPath);
}
