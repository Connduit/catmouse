#pragma once

namespace arena {
class Memory;
}

namespace arena::cheat {

class SessionLog;

class Aimbot {
public:
    void setEnabled(bool enabled, SessionLog& log);
    bool enabled() const { return enabled_; }
    void apply(Memory& reader) const;

private:
    bool enabled_{};
};

} // namespace arena::cheat
