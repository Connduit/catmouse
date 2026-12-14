#pragma once

namespace Arena
{

enum class MatchOutcome
{
    Active,
    Victory,
    Defeat
};

class Match
{
public:
    static constexpr unsigned killTarget = 100;
    static constexpr float durationSeconds = 300.0f;

    void reset();
    void advance(float seconds);
    void recordKill();

    unsigned kills() const
    {
        return kills_;
    }
    float remainingSeconds() const
    {
        return remainingSeconds_;
    }
    MatchOutcome outcome() const
    {
        return outcome_;
    }
    bool finished() const
    {
        return outcome_ != MatchOutcome::Active;
    }

private:
    unsigned kills_{};
    float remainingSeconds_{durationSeconds};
    MatchOutcome outcome_{MatchOutcome::Active};
};

} // namespace Arena
