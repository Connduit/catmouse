#pragma once

#include "player.hpp"

namespace Arena
{

class InputBuffer
{
public:
    Vec3 sample();
    Command consume();

private:
    Command pending_;
    bool firePressed_{};
};

} // namespace Arena
