#include "scoring.hpp"

#include <algorithm>
#include <limits>
#include <utility>

namespace Arena::anticheat
{
namespace
{

constexpr unsigned maxScore = 100;
constexpr unsigned clearWindowDecay = 10;
constexpr unsigned confidencePerKind = 20;
constexpr std::size_t maxReasons = 8;

unsigned evidenceWeight(EVIDENCE_KIND kind)
{
    switch (kind)
    {
    case EVIDENCE_KIND::EXECUTABLE:
    case EVIDENCE_KIND::RUNTIME:
        return 40;
    case EVIDENCE_KIND::HEALTH:
    case EVIDENCE_KIND::AMMUNITION:
        return 25;
    case EVIDENCE_KIND::MODULE:
    case EVIDENCE_KIND::TELEMETRY:
    case EVIDENCE_KIND::BEHAVIOR:
        return 15;
    }
    return 0;
}

void increment(unsigned& count)
{
    if (count < std::numeric_limits<unsigned>::max())
        ++count;
}

} // namespace

void EvidenceScorer::reset()
{
    *this = EvidenceScorer{};
}

void EvidenceScorer::observe(EVIDENCE_KIND kind, std::string reason)
{
    const unsigned weight = evidenceWeight(kind);
    if (weight == 0)
        return;

    if (std::ranges::find(kinds_, kind) == kinds_.end())
        kinds_.push_back(kind);

    if (!reason.empty())
    {
        const auto previous = std::ranges::find(reasons_, reason);
        if (previous != reasons_.end())
            reasons_.erase(previous);
        else if (reasons_.size() == maxReasons)
            reasons_.erase(reasons_.begin());
        reasons_.push_back(std::move(reason));
    }

    score_ = std::min(maxScore, score_ + weight);
    if (kind != EVIDENCE_KIND::BEHAVIOR)
        increment(integrityFailures_);
}

void EvidenceScorer::observeBehaviorWindow(bool suspicious, std::string reason)
{
    if (suspicious)
    {
        observe(EVIDENCE_KIND::BEHAVIOR, std::move(reason));
        increment(suspiciousWindows_);
    }
    else
    {
        observeClearWindow();
    }
}

void EvidenceScorer::observeClearWindow()
{
    score_ -= std::min(score_, clearWindowDecay);
    if (score_ == 0)
    {
        kinds_.clear();
        reasons_.clear();
    }
}

ScoreSnapshot EvidenceScorer::current() const
{
    // Corroboration measures distinct kinds of evidence while the score is active.
    const unsigned confidence = std::min(score_, confidencePerKind * static_cast<unsigned>(kinds_.size()));
    return {score_, confidence, suspiciousWindows_, integrityFailures_, reasons_};
}

} // namespace Arena::anticheat
