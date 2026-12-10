#pragma once

#include "behavior.hpp"

namespace arena::behavior_detail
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

} // namespace arena::behavior_detail
