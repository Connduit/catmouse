#include "match.hpp"

#include <algorithm>

namespace Arena
{

void Match::reset()
{
    kills_ = 0;
    remainingSeconds_ = durationSeconds;
    outcome_ = MatchOutcome::Active;
}

void Match::advance(float seconds)
{
    if (finished())
    {
        return;
    }

    remainingSeconds_ = std::max(0.0f, remainingSeconds_ - seconds);
    if (remainingSeconds_ <= 0.0f)
    {
        outcome_ = MatchOutcome::Defeat;
    }
}

void Match::recordKill()
{
    if (finished())
    {
        return;
    }

    ++kills_;
    if (kills_ >= killTarget)
    {
        kills_ = killTarget;
        outcome_ = MatchOutcome::Victory;
    }
}

} // namespace Arena
