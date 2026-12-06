#pragma once

#include <raylib.h>

namespace arena {

class SecurityHarness;

void pollSecurityInput(SecurityHarness& harness);
void drawSecurityOverlay(const SecurityHarness& harness, Font font);

} // namespace arena
