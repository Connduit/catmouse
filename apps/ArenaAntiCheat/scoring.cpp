#include "scoring.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

namespace Arena::anticheat
{
namespace
{

unsigned strength(EVIDENCE_KIND kind)
{
    switch (kind)
    {
    case EVIDENCE_KIND::EXECUTABLE:
        return 70;
    case EVIDENCE_KIND::RUNTIME:
        return 60;
    case EVIDENCE_KIND::TELEMETRY:
        return 45;
    case EVIDENCE_KIND::HEALTH:
    case EVIDENCE_KIND::AMMUNITION:
        return 35;
    case EVIDENCE_KIND::MODULE:
        return 25;
    case EVIDENCE_KIND::BEHAVIOR:
        return 15;
    }
    return 0;
}

unsigned quality(EVIDENCE_KIND kind)
{
    switch (kind)
    {
    case EVIDENCE_KIND::EXECUTABLE:
    case EVIDENCE_KIND::RUNTIME:
        return 95;
    case EVIDENCE_KIND::TELEMETRY:
        return 85;
    case EVIDENCE_KIND::HEALTH:
    case EVIDENCE_KIND::AMMUNITION:
        return 80;
    case EVIDENCE_KIND::MODULE:
        return 65;
    case EVIDENCE_KIND::BEHAVIOR:
        return 55;
    }
    return 0;
}

} // namespace

void EvidenceScorer::reset()
{
    score_ = confidence_ = suspiciousWindows_ = integrityFailures_ = evidenceKinds_ = 0;
    kinds_.clear();
    reasons_.clear();
}

void EvidenceScorer::observe(EVIDENCE_KIND kind, std::string reason)
{
    score_ = std::min(100u, score_ + strength(kind));
    confidence_ = std::min(100u, std::max(confidence_, quality(kind)) + 
                                      (evidenceKinds_ > 0 ? 5u : 0u));
    if (std::ranges::find(kinds_, kind) == kinds_.end())
    {
        kinds_.push_back(kind);
        evidenceKinds_ = static_cast<unsigned>(kinds_.size());
    }
    if (kind == EVIDENCE_KIND::EXECUTABLE || kind == EVIDENCE_KIND::RUNTIME)
    {
        ++integrityFailures_;
    }
    if (!reason.empty() && std::ranges::find(reasons_, reason) == reasons_.end())
    {
        reasons_.push_back(std::move(reason));
        if (reasons_.size() > 4)
        {
            reasons_.erase(reasons_.begin());
        }
    }
}

void EvidenceScorer::observeBehaviorWindow(bool suspicious, std::string reason)
{
    if (suspicious)
    {
        ++suspiciousWindows_;
        observe(EVIDENCE_KIND::BEHAVIOR, std::move(reason));
    }
    else
    {
        observeCleanWindow();
    }
}

void EvidenceScorer::observeCleanWindow()
{
    score_ = score_ > 2 ? score_ - 2 : 0;
}

ScoreSnapshot EvidenceScorer::current() const
{
    return {score_, confidence_, suspiciousWindows_, integrityFailures_, reasons_};
}

} // namespace Arena::anticheat
