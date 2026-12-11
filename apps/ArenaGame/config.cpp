#include "config.hpp"

#include <string>

namespace Arena
{
bool initializeWindow()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "ArenaGame");
    if (!IsWindowReady())
    {
        return false;
    }
    SetWindowMinSize(400, 300);
    DisableCursor();
    SetTargetFPS(120);
    return true;
}

Font loadHudFont()
{
    const auto path = std::string(GetApplicationDirectory()) + "assets/AtkinsonHyperlegible-Regular.ttf";
    const Font font = LoadFontEx(path.c_str(), 32, nullptr, 0);
    if (font.texture.id != GetFontDefault().texture.id)
    {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }
    return font;
}
}
