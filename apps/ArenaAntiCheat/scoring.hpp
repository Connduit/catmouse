#pragma once

#include <string>
#include <vector>

namespace Arena::anticheat
{

enum class EVIDENCE_KIND
{
    EXECUTABLE,
    RUNTIME,
    MODULE,
    TELEMETRY,
    HEALTH,
    AMMUNITION,
    BEHAVIOR
};

struct ScoreSnapshot
{
    unsigned score{};
    unsigned confidence{};
    unsigned suspiciousWindows{};
    unsigned integrityFailures{};
    std::vector<std::string> reasons;
};

class EvidenceScorer
{
public:
    void reset();
    void observe(EVIDENCE_KIND kind, std::string reason);
    void observeBehaviorWindow(bool suspicious, std::string reason);
    void observeClearWindow();
    ScoreSnapshot current() const;

private:
    unsigned score_{};
    unsigned confidence_{};
    unsigned suspiciousWindows_{};
    unsigned integrityFailures_{};
    unsigned evidenceKinds_{};
    std::vector<EVIDENCE_KIND> kinds_;
    std::vector<std::string> reasons_;
};

} // namespace Arena::anticheat
