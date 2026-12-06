// Fallback backend for platforms without an injected-input check yet (currently Linux/macOS).
// The reaction-time check still works; only provenance detection is missing.
#include "anticheat/input_monitor.h"

namespace {
class StubMonitor : public InputMonitor {
public:
    void start() override {}
    void stop() override {}
    bool supported() const override { return false; }
    int injectedClicks() const override { return 0; }
    int injectedMoves() const override { return 0; }
};
}  // namespace

std::unique_ptr<InputMonitor> makeInputMonitor() { return std::make_unique<StubMonitor>(); }
