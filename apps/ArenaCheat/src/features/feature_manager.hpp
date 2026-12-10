#pragma once

#include "feature.hpp"

#include <array>
#include <cstddef>

namespace arena::cheat
{

class SessionLog;

class FeatureManager
{
public:
    explicit FeatureManager(SessionLog& log);
    bool enabled(FeatureId id) const;
    void toggle(FeatureId id);
    void update(Memory& memory) const;

private:
    SessionLog& log_;
    std::array<Feature, static_cast<std::size_t>(FeatureId::count)> features_;
};

} // namespace arena::cheat
