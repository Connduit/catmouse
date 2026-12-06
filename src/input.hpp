#pragma once

#include "player.hpp"

namespace arena {

class InputBuffer {
public:
    void sample();
    Command consume();

private:
    Command pending_;
    bool firePressed_{};
};

} // namespace arena
