#pragma once

#include "behavior.hpp"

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
