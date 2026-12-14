#pragma once

#include "player.hpp"

namespace Arena
{

class InputBuffer
{
public:
    Vec3 sample(float mouseSensitivity, bool invertMouseY, bool enabled);
    Command consume();
    void clear();

private:
    Command pending_;
    bool firePressed_{};
};

} // namespace Arena
