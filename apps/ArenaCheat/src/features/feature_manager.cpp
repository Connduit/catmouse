#include "feature_manager.hpp"

#include "aimbot.hpp"
#include "diagnostics/session_log.hpp"
#include "infinite_ammo.hpp"
#include "infinite_health.hpp"
#include "speed.hpp"

namespace Arena::Cheat
{

FeatureManager::FeatureManager(SessionLog& log)
    : log_(log)
{
    features_[static_cast<std::size_t>(FEATURE_ID::INFINITE_HEALTH)] =
        {"infinite-health", applyInfiniteHealth};
    features_[static_cast<std::size_t>(FEATURE_ID::INFINITE_AMMO)] =
        {"infinite-ammo", applyInfiniteAmmo};
    features_[static_cast<std::size_t>(FEATURE_ID::AIMBOT)] = {"aimbot", applyAimbot};
    features_[static_cast<std::size_t>(FEATURE_ID::SPEED)] = {"speed", applySpeed};
}

bool FeatureManager::enabled(FEATURE_ID id) const
{
    return features_.at(static_cast<std::size_t>(id)).enabled;
}

void FeatureManager::toggle(FEATURE_ID id)
{
    auto& feature = features_.at(static_cast<std::size_t>(id));
    feature.enabled = !feature.enabled;
    log_.featureChanged(feature.name, feature.enabled);
}

void FeatureManager::update(const Game& memory) const
{
    for (const auto& feature : features_)
    {
        if (feature.enabled)
        {
            feature.apply(memory);
        }
    }
}

} // namespace Arena::Cheat
