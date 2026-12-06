#include "security_overlay.hpp"

#include "security_harness.hpp"

namespace arena {

void pollSecurityInput(SecurityHarness& harness) {
    if (IsKeyPressed(KEY_F6)) {
        harness.setInfiniteHealth(!harness.infiniteHealth());
    }
    if (IsKeyPressed(KEY_F7)) {
        harness.setInfiniteAmmo(!harness.infiniteAmmo());
    }
}

void drawSecurityOverlay(const SecurityHarness& harness, Font font) {
    constexpr float width = 245;
    constexpr float height = 76;
    const bool narrow = GetScreenWidth() < 640;
    const float x = narrow ? 12.0f : GetScreenWidth() - width - 12;
    const float y = narrow ? GetScreenHeight() - height - 67 : 12.0f;
    DrawRectangleRec({x, y, width, height}, {12, 16, 22, 235});
    DrawTextEx(font, "Development security test", {x + 10, y + 6}, 18, 0.5f, GOLD);
    DrawTextEx(font, TextFormat("F6  Infinite health  %s", harness.infiniteHealth() ? "ON" : "OFF"),
               {x + 10, y + 29}, 18, 0.5f, RAYWHITE);
    DrawTextEx(font, TextFormat("F7  Infinite ammo   %s", harness.infiniteAmmo() ? "ON" : "OFF"),
               {x + 10, y + 52}, 18, 0.5f, RAYWHITE);
}

} // namespace arena
