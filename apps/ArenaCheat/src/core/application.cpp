#include "application.hpp"

#include "diagnostics/session_log.hpp"
#include "features/live_game_session.hpp"
#include "gui/menu.hpp"

#include <raylib.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace arena::cheat {
namespace {

class ApplicationWindow {
public:
    ApplicationWindow() {
        SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
        InitWindow(478, 458, "ArenaCheat");
        if (!IsWindowReady()) {
            return;
        }

        SetTargetFPS(60);
        directory_ = GetApplicationDirectory();
        font_ = LoadFontEx((directory_ + "assets/AtkinsonHyperlegible-Regular.ttf").c_str(),
                           32, nullptr, 0);
        if (ownsFont()) {
            SetTextureFilter(font_.texture, TEXTURE_FILTER_BILINEAR);
        }
    }

    ~ApplicationWindow() {
        if (ready()) {
            if (ownsFont()) {
                UnloadFont(font_);
            }
            CloseWindow();
        }
    }

    ApplicationWindow(const ApplicationWindow&) = delete;
    ApplicationWindow& operator=(const ApplicationWindow&) = delete;

    bool ready() const { return IsWindowReady(); }
    Font font() const { return font_; }
    std::filesystem::path directory() const {
        return std::filesystem::path(std::u8string(directory_.begin(), directory_.end()));
    }

private:
    bool ownsFont() const {
        return font_.texture.id != 0 && font_.texture.id != GetFontDefault().texture.id;
    }

    std::string directory_;
    Font font_{};
};

} // namespace

int runApplication() {
    const ApplicationWindow window;
    if (!window.ready()) {
        std::cerr << "ArenaCheat could not initialize its window\n";
        return 1;
    }
    const auto directory = window.directory();
    SessionLog log(directory);
    LiveGameSession session(directory, log);
    Menu menu(window.font(), session);
    menu.run();
    return 0;
}

} // namespace arena::cheat
