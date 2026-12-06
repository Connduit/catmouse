// Platform abstraction for "was this input produced by a physical device?"
// Each platform provides makeInputMonitor() in its own .cpp (selected in CMakeLists.txt).
#pragma once
#include <memory>

class InputMonitor {
public:
    virtual ~InputMonitor() = default;
    virtual void start() = 0;                 // resets counters and begins watching
    virtual void stop() = 0;                  // safe to call more than once
    virtual bool supported() const = 0;       // false = this platform has no backend yet
    virtual int injectedClicks() const = 0;
    virtual int injectedMoves() const = 0;
};

std::unique_ptr<InputMonitor> makeInputMonitor();
