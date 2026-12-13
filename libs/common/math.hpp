#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

namespace Arena
{

struct Vec3
{
    float x{}, y{}, z{};

    Vec3 operator+(Vec3 other) const
    {
        return {x + other.x, y + other.y, z + other.z};
    }
    Vec3 operator-(Vec3 other) const
    {
        return {x - other.x, y - other.y, z - other.z};
    }
    Vec3 operator*(float scale) const
    {
        return {x * scale, y * scale, z * scale};
    }
};

inline Vec3 calculateAngle(Vec3 origin, Vec3 target)
{
    const Vec3 offset = target - origin;
    const float horizontalDistance = std::sqrt(offset.x * offset.x + offset.z * offset.z);
    return {std::atan2(offset.x, -offset.z), std::atan2(offset.y, horizontalDistance), 0.0f};
}

struct Box
{
    Vec3 min, max;
};

inline Box bodyBox(Vec3 feet, float radius, float height)
{
    return {feet + Vec3{-radius, 0, -radius}, feet + Vec3{radius, height, radius}};
}

inline std::optional<float> rayDistance(Vec3 origin, Vec3 direction, Box box, float range)
{
    float entry = 0;
    float exit = range;
    const auto clip = [&](float start, float axis, float low, float high)
    {
        if (std::abs(axis) < 0.000001f)
        {
            return start >= low && start <= high;
        }
        float first = (low - start) / axis;
        float last = (high - start) / axis;
        if (first > last)
        {
            std::swap(first, last);
        }
        entry = std::max(entry, first);
        exit = std::min(exit, last);
        return entry <= exit;
    };
    if (clip(origin.x, direction.x, box.min.x, box.max.x) &&
        clip(origin.y, direction.y, box.min.y, box.max.y) &&
        clip(origin.z, direction.z, box.min.z, box.max.z))
    {
        return entry;
    }
    return std::nullopt;
}

} // namespace Arena
