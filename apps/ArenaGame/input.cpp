#include "input.hpp"

#include <raylib.h>

namespace Arena
{

Vec3 InputBuffer::sample(float mouseSensitivity, bool invertMouseY, bool enabled)
{
    if (!enabled)
    {
        clear();
        return {};
    }

    const Vector2 mouse = GetMouseDelta();
    pending_.yawDelta += mouse.x * mouseSensitivity;
    pending_.pitchDelta += (invertMouseY ? mouse.y : -mouse.y) * mouseSensitivity;
    pending_.forward = static_cast<float>(IsKeyDown(KEY_W)) - static_cast<float>(IsKeyDown(KEY_S));
    pending_.strafe = static_cast<float>(IsKeyDown(KEY_D)) - static_cast<float>(IsKeyDown(KEY_A));
    pending_.sprint = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    pending_.jump |= IsKeyPressed(KEY_SPACE);
    pending_.fire = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    firePressed_ |= IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    pending_.reload |= IsKeyPressed(KEY_R);
    return {mouse.x, mouse.y, 0};
}

Command InputBuffer::consume()
{
    Command command = pending_;
    command.fire |= firePressed_;
    pending_.yawDelta = 0;
    pending_.pitchDelta = 0;
    pending_.jump = false;
    pending_.reload = false;
    firePressed_ = false;
    return command;
}

void InputBuffer::clear()
{
    pending_ = {};
    firePressed_ = false;
    GetMouseDelta();
}

} // namespace Arena
