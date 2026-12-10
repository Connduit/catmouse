#pragma once

#include "feature.hpp"

#include <array>
#include <cstddef>

namespace Arena::Cheat
{

class SessionLog;

class FeatureManager
{
public:
    explicit FeatureManager(SessionLog& log);
    bool enabled(FEATURE_ID id) const;
    void toggle(FEATURE_ID id);
    void update(const Game& memory) const;

private:
    SessionLog& log_;
    std::array<Feature, static_cast<std::size_t>(FEATURE_ID::COUNT)> features_;
};

} // namespace Arena::Cheat
