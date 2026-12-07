#include "menu.hpp"

#include <fstream>
#include <iostream>
#include <string>

int main() {
    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(478, 458, "ArenaCheat");
    if (!IsWindowReady()) {
        return 1;
    }
    SetTargetFPS(60);
    const std::string directory = GetApplicationDirectory();
    const std::string fontPath = directory + "assets/AtkinsonHyperlegible-Regular.ttf";
    const Font font = LoadFontEx(fontPath.c_str(), 32, nullptr, 0);
    if (font.texture.id != GetFontDefault().texture.id) {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }

    const std::filesystem::path applicationDirectory(std::u8string(directory.begin(), directory.end()));
    std::ofstream logFile(applicationDirectory / "ArenaCheat.log", std::ios::app);
    std::ostream& log = logFile ? logFile : std::clog;
    arena::ArenaLabMonitor monitor(applicationDirectory, log);
    Menu menu(font, monitor);
    menu.run();

    UnloadFont(font);
    CloseWindow();
}
