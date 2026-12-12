#include "behavior.hpp"

#include <numbers>

namespace Arena
{
namespace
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

constexpr double degrees = 180.0 / std::numbers::pi;
constexpr double fullTurn = 2 * std::numbers::pi;

double yawDelta(double delta)
{
    return std::remainder(delta, fullTurn);
}

std::optional<TargetAngles> anglesTo(const AimFrame& frame, const AimTarget& target)
{
    const auto offset = target.position - (frame.position + Vec3{0, frame.eyeHeight, 0});
    if (!target.visible || std::hypot(offset.x, offset.y, offset.z) < 0.001)
    {
        return std::nullopt;
    }
    const double yaw = std::atan2(offset.x, -offset.z);
    const double pitch = std::atan2(offset.y, std::hypot(offset.x, offset.z));
    return TargetAngles{yaw, pitch, degrees * std::hypot(yawDelta(yaw - frame.yaw) * std::cos((pitch + frame.pitch) / 2), pitch - frame.pitch)};
}

} // namespace

std::optional<BehaviorConfig> loadBehaviorConfig(const std::filesystem::path& path)
{
    constexpr Setting settings[]{
        {"windowSeconds", &BehaviorConfig::windowSeconds, 2, 120},
        {"minSamples", &BehaviorConfig::minSamples, 10, 10000},
        {"maxGapSeconds", &BehaviorConfig::maxGapSeconds, 0.03, 1},
        {"attentionDegrees", &BehaviorConfig::attentionDegrees, 5, 90},
        {"lockDegrees", &BehaviorConfig::lockDegrees, 0.1, 5},
        {"fastSeconds", &BehaviorConfig::fastSeconds, 0.02, 1},
        {"snapSpeed", &BehaviorConfig::snapSpeed, 50, 5000},
        {"directness", &BehaviorConfig::directness, 0.1, 1},
        {"minAcquisitions", &BehaviorConfig::minAcquisitions, 2, 100},
        {"minSwitches", &BehaviorConfig::minSwitches, 2, 100},
        {"switchSeconds", &BehaviorConfig::switchSeconds, 0.05, 2},
        {"movingDegreesPerSecond", &BehaviorConfig::movingDegreesPerSecond, 1, 100},
        {"trackingErrorSpeed", &BehaviorConfig::trackingErrorSpeed, 1, 100},
        {"trackingSeconds", &BehaviorConfig::trackingSeconds, 0.5, 15},
        {"trackingRatio", &BehaviorConfig::trackingRatio, 0.5, 1},
        {"minShots", &BehaviorConfig::minShots, 4, 200},
        {"accuracyRatio", &BehaviorConfig::accuracyRatio, 0.5, 1},
        {"suspiciousScore", &BehaviorConfig::suspiciousScore, 1, 100},
    };
    BehaviorConfig config;
    std::ifstream in(path);
    in.imbue(std::locale::classic());
    if (!in)
    {
        return std::nullopt;
    }
    for (std::string key; in >> key;)
    {
        const auto setting = std::ranges::find_if(settings, [&](const auto& item)
                                                  {
                                                      return key == item.name;
                                                  });
        double value{};
        if (setting == std::end(settings) || !(in >> value) ||
            !std::isfinite(value) || value < setting->low || value > setting->high)
        {
            return std::nullopt;
        }
        config.*(setting->value) = value;
    }
    if (!in.eof() || config.lockDegrees >= config.attentionDegrees)
    {
        return std::nullopt;
    }
    return config;
}

void BehaviorAnalyzer::resetWindow()
{
    stats_ = {};
    trackedTime_ = acquisitionTime_ = directPaths_ = speedIntegral_ = 0;
    rapidAcquisitions_ = rapidSwitches_ = 0;
}

void BehaviorAnalyzer::disconnect()
{
    ++continuityEpoch_;
    previous_.reset();
    velocity_.reset();
    encounter_ = {};
    lastLock_ = -1;
    resetWindow();
}

std::optional<BehaviorSummary> BehaviorAnalyzer::ingest(const AimFrame& frame)
{
    if (frame.sequence <= lastSequence_)
    {
        return std::nullopt;
    }
    if (!validAimFrame(frame) || frame.time <= lastTimestamp_)
    {
        disconnect();
        lastSequence_ = frame.sequence;
        return std::nullopt;
    }
    const bool contiguous = previous_ && frame.sequence == lastSequence_ + 1 &&
                            frame.time - lastTimestamp_ >= 0.0001 &&
                            frame.time - lastTimestamp_ <= config_.maxGapSeconds &&
                            frame.frameTime <= config_.maxGapSeconds;
    if (previous_ && !contiguous)
    {
        disconnect();
    }
    lastSequence_ = frame.sequence;
    lastTimestamp_ = frame.time;
    ++totalSamples_;
    ++stats_.samples;
    stats_.shots += frame.shots;
    stats_.hits += frame.hits;
    if (previous_)
    {
        const double dt = frame.time - previous_->time;
        stats_.seconds += dt;
        if (frame.continuous && previous_->continuous)
        {
            const double pitchScale = std::cos((frame.pitch + previous_->pitch) / 2);
            const Motion velocity{degrees * yawDelta(frame.yaw - previous_->yaw) * pitchScale / dt,
                                  degrees * (frame.pitch - previous_->pitch) / dt};
            const auto speed = std::hypot(velocity.yaw, velocity.pitch);
            speedIntegral_ += speed * dt;
            stats_.peakSpeed = std::max(stats_.peakSpeed, speed);
            stats_.mousePixels += std::hypot(frame.mouseX, frame.mouseY);
            if (velocity_)
            {
                const double accel = std::hypot(velocity.yaw - velocity_->yaw,
                                                velocity.pitch - velocity_->pitch) /
                                     ((dt + previousDt_) / 2);
                stats_.peakAcceleration = std::max(stats_.peakAcceleration, accel);
            }
            velocity_ = velocity;
            previousDt_ = dt;
            observeTargets(frame, dt, speed * dt, speed);
        }
        else
        {
            velocity_.reset();
            encounter_ = {};
            lastLock_ = -1;
        }
    }
    previous_ = frame;
    if (stats_.seconds < config_.windowSeconds)
    {
        return std::nullopt;
    }
    auto summary = current();
    resetWindow();
    return summary;
}

void BehaviorAnalyzer::observeTargets(const AimFrame& frame, double dt, double movement,
                                      double speed)
{
    int best = -1;
    double bestError = config_.attentionDegrees;
    for (std::size_t i = 0; i < frame.enemies.size(); ++i)
    {
        if (const auto target = anglesTo(frame, frame.enemies[i]); target && target->error < bestError)
        {
            best = static_cast<int>(i);
            bestError = target->error;
        }
    }
    if (best < 0)
    {
        encounter_ = {};
        return;
    }
    if (encounter_.target != best)
    {
        encounter_ = {best, frame.time, 0, 0, frame.yaw, frame.pitch};
        if (bestError <= config_.lockDegrees)
        {
            // Count a one-frame acquisition only with a visible, previously off-center target.
            const auto prior = anglesTo(*previous_, previous_->enemies[best]);
            if (prior && prior->error > config_.lockDegrees)
            {
                encounter_.started = previous_->time;
                encounter_.yaw = previous_->yaw;
                encounter_.pitch = previous_->pitch;
            }
            else
            {
                encounter_.locked = true;
                if (lastLock_ < 0)
                {
                    lastLock_ = best;
                    lastLockTime_ = frame.time;
                }
            }
        }
        else
        {
            return;
        }
    }
    if (encounter_.locked && bestError > config_.lockDegrees * 2)
    {
        encounter_ = {best, frame.time, 0, 0, frame.yaw, frame.pitch};
        return;
    }
    encounter_.path += movement;
    encounter_.peakSpeed = std::max(encounter_.peakSpeed, speed);
    if (!encounter_.locked && bestError <= config_.lockDegrees)
    {
        encounter_.locked = true;
        const double elapsed = frame.time - encounter_.started;
        const double displacement = degrees * std::hypot(
                                                  yawDelta(frame.yaw - encounter_.yaw) * std::cos((frame.pitch + encounter_.pitch) / 2),
                                                  frame.pitch - encounter_.pitch);
        const double directness = encounter_.path > 0
                                      ? std::min(1.0, displacement / encounter_.path)
                                      : 0;
        ++stats_.acquisitions;
        acquisitionTime_ += elapsed;
        directPaths_ += directness;
        const bool rapid = elapsed <= config_.fastSeconds && encounter_.peakSpeed >= config_.snapSpeed &&
                           directness >= config_.directness;
        rapidAcquisitions_ += rapid;
        if (lastLock_ >= 0 && lastLock_ != best)
        {
            ++stats_.switches;
            rapidSwitches_ += rapid && frame.time - lastLockTime_ <= config_.switchSeconds;
        }
        lastLock_ = best;
        lastLockTime_ = frame.time;
    }

    if (encounter_.locked && bestError <= config_.lockDegrees && lastLock_ == best)
    {
        lastLockTime_ = frame.time;
    }
    const auto target = anglesTo(frame, frame.enemies[best]);
    const auto prior = anglesTo(*previous_, previous_->enemies[best]);
    if (target && prior && encounter_.locked)
    {
        const double yawStep = yawDelta(target->yaw - prior->yaw);
        const double pitchStep = target->pitch - prior->pitch;
        const double scale = std::cos((target->pitch + prior->pitch) / 2);
        const double targetSpeed = degrees * std::hypot(yawStep * scale, pitchStep) / dt;
        if (targetSpeed >= config_.movingDegreesPerSecond)
        {
            stats_.trackingSeconds += dt;
            const double errorSpeed = degrees * std::hypot(yawDelta(frame.yaw - previous_->yaw - yawStep) * scale, frame.pitch - previous_->pitch - pitchStep) / dt;
            if (bestError <= config_.lockDegrees && errorSpeed <= config_.trackingErrorSpeed)
            {
                trackedTime_ += dt;
            }
        }
    }
}

BehaviorSummary BehaviorAnalyzer::current() const
{
    BehaviorSummary summary;
    summary.stats = stats_;
    auto& stats = summary.stats;
    stats.meanSpeed = stats.seconds ? speedIntegral_ / stats.seconds : 0;
    stats.meanAcquisitionMs = stats.acquisitions ? 1000 * acquisitionTime_ / stats.acquisitions : 0;
    stats.meanDirectness = stats.acquisitions ? directPaths_ / stats.acquisitions : 0;
    stats.trackingRatio = stats.trackingSeconds ? trackedTime_ / stats.trackingSeconds : 0;
    if (stats.samples < config_.minSamples ||
        (stats.acquisitions < config_.minAcquisitions && stats.trackingSeconds < config_.trackingSeconds &&
         stats.shots < config_.minShots))
    {
        return summary;
    }
    summary.status = BEHAVIOR_STATUS::NORMAL;
    const auto add = [&](bool contributes, unsigned weight, std::string description)
    {
        if (contributes)
        {
            summary.score += weight;
            summary.observations.push_back(std::move(description));
        }
    };
    add(rapidAcquisitions_ >= config_.minAcquisitions, 30,
        std::to_string(rapidAcquisitions_) + " fast, direct acquisitions");
    add(rapidSwitches_ >= config_.minSwitches, 20,
        std::to_string(rapidSwitches_) + " fast target switches");
    add(stats.trackingSeconds >= config_.trackingSeconds && stats.trackingRatio >= config_.trackingRatio,
        30, "Sustained low-error tracking of moving targets");
    add(stats.shots >= config_.minShots &&
            static_cast<double>(stats.hits) / stats.shots >= config_.accuracyRatio,
        20, "High hit rate over enough shots");
    if (summary.score >= config_.suspiciousScore && summary.observations.size() >= 2)
    {
        summary.status = BEHAVIOR_STATUS::SUSPICIOUS;
    }
    return summary;
}

} // namespace Arena
