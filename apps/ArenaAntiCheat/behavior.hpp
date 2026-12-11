#pragma once

#include "aim_telemetry.hpp"

namespace Arena
{

enum class BEHAVIOR_STATUS
{
    INSUFFICIENT,
    NORMAL,
    SUSPICIOUS
};

struct BehaviorConfig
{
    double windowSeconds{12};
    double minSamples{120};
    double maxGapSeconds{0.2};
    double attentionDegrees{30};
    double lockDegrees{2.5};
    double fastSeconds{0.14};
    double snapSpeed{450};
    double directness{0.92};
    double minAcquisitions{3};
    double minSwitches{3};
    double switchSeconds{0.5};
    double movingDegreesPerSecond{8};
    double trackingErrorSpeed{12};
    double trackingSeconds{1.5};
    double trackingRatio{0.90};
    double minShots{12};
    double accuracyRatio{0.90};
    double suspiciousScore{65};
};

std::optional<BehaviorConfig> loadBehaviorConfig(const std::filesystem::path& path);

struct AimStatistics
{
    std::uint64_t samples{}, acquisitions{}, switches{}, shots{}, hits{};
    double seconds{}, meanSpeed{}, peakSpeed{}, peakAcceleration{}, mousePixels{};
    double meanAcquisitionMs{}, meanDirectness{}, trackingSeconds{}, trackingRatio{};
};

struct BehaviorSummary
{
    BEHAVIOR_STATUS status{BEHAVIOR_STATUS::INSUFFICIENT};
    AimStatistics stats;
    unsigned score{};
    std::vector<std::string> observations;
};

class BehaviorAnalyzer
{
public:
    explicit BehaviorAnalyzer(BehaviorConfig config = {})
        : config_(config)
    {
    }
    std::optional<BehaviorSummary> ingest(const AimFrame& frame);
    void disconnect();
    BehaviorSummary current() const;
    auto totalSamples() const
    {
        return totalSamples_;
    }
    auto continuityEpoch() const
    {
        return continuityEpoch_;
    }

private:
    struct Motion
    {
        double yaw{}, pitch{};
    };
    struct Encounter
    {
        int target{-1};
        double started{}, path{}, peakSpeed{};
        float yaw{}, pitch{};
        bool locked{};
    };

    void resetWindow();
    void observeTargets(const AimFrame& frame, double dt, double movement, double speed);

    BehaviorConfig config_;
    std::optional<AimFrame> previous_;
    std::optional<Motion> velocity_;
    Encounter encounter_;
    int lastLock_{-1};
    double lastLockTime_{};
    AimStatistics stats_;
    double trackedTime_{}, acquisitionTime_{}, directPaths_{}, speedIntegral_{}, previousDt_{};
    unsigned rapidAcquisitions_{}, rapidSwitches_{};
    std::uint64_t lastSequence_{}, totalSamples_{}, continuityEpoch_{};
    double lastTimestamp_{-1};
};

} // namespace Arena

namespace Arena::behavior_detail
{

struct TargetAngles
{
    double yaw{}, pitch{};
    double error{};
};

struct Setting
{
    const char* name;
    double BehaviorConfig::* value;
    double low;
    double high;
};

} // namespace Arena::behavior_detail
