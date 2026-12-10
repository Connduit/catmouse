#pragma once

#include <chrono>
#include <cstdint>

namespace arena
{

enum class ObservationFreshness
{
    unavailable,
    valid,
    stale
};

struct SnapshotMetadata
{
    using Clock = std::chrono::steady_clock;

    Clock::time_point observedAt{};
    std::uint64_t sequence{};

    ObservationFreshness freshnessAt(Clock::time_point now) const
    {
        if (sequence == 0 || now < observedAt)
        {
            return ObservationFreshness::unavailable;
        }
        return now - observedAt >= std::chrono::seconds(1)
                   ? ObservationFreshness::stale
                   : ObservationFreshness::valid;
    }
};

} // namespace arena
