#include "config.hpp"
#include "match.hpp"

int main()
{
    if (!Arena::initializeWindow())
    {
        return 1;
    }
    const Font hudFont = Arena::loadHudFont();
    Arena::runMatch(hudFont);
    UnloadFont(hudFont);
    EnableCursor();
    CloseWindow();
}
