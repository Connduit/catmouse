#include "feature_manager.hpp"

#include "aimbot.hpp"
#include "diagnostics/session_log.hpp"
#include "infinite_ammo.hpp"
#include "infinite_health.hpp"

namespace arena::cheat
{

FeatureManager::FeatureManager(SessionLog& log)
    : log_(log)
{
    features_[static_cast<std::size_t>(FeatureId::infiniteHealth)] =
        {"infinite-health", applyInfiniteHealth};
    features_[static_cast<std::size_t>(FeatureId::infiniteAmmo)] =
        {"infinite-ammo", applyInfiniteAmmo};
    features_[static_cast<std::size_t>(FeatureId::aimbot)] = {"aimbot", applyAimbot};
}

bool FeatureManager::enabled(FeatureId id) const
{
    return features_.at(static_cast<std::size_t>(id)).enabled;
}

void FeatureManager::toggle(FeatureId id)
{
    auto& feature = features_.at(static_cast<std::size_t>(id));
    feature.enabled = !feature.enabled;
    log_.featureChanged(feature.name, feature.enabled);
}

void FeatureManager::update(Memory& memory) const
{
    for (const auto& feature : features_)
    {
        if (feature.enabled)
        {
            feature.apply(memory);
        }
    }
}

} // namespace arena::cheat
