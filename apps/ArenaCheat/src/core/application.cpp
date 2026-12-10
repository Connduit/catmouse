#include "application.hpp"

#include "diagnostics/session_log.hpp"
#include "gui/menu.hpp"

#include <raylib.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace arena::cheat {

ApplicationWindow::ApplicationWindow() {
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

ApplicationWindow::~ApplicationWindow() {
    if (ready()) {
        if (ownsFont()) {
            UnloadFont(font_);
        }
        CloseWindow();
    }
}

std::filesystem::path ApplicationWindow::directory() const {
    return std::filesystem::path(std::u8string(directory_.begin(), directory_.end()));
}

bool ApplicationWindow::ownsFont() const {
    return font_.texture.id != 0 && font_.texture.id != GetFontDefault().texture.id;
}

LiveGameSession::LiveGameSession(const std::filesystem::path& applicationDirectory, SessionLog& log)
    : target_(applicationDirectory), log_(log) {}

TargetObservation LiveGameSession::refresh() {
    const auto process = target_.scan();
    TargetObservation result{process.status, process.pid};
    if (process.status == TargetStatus::detected) {
        if (attachedPid_ != process.pid || attachedExecutable_ != process.executable) {
            reader_.detach();
            if (reader_.attach(process.pid, process.executable)) {
                attachedPid_ = process.pid;
                attachedExecutable_ = process.executable;
            } else {
                attachedPid_ = 0;
                attachedExecutable_.clear();
            }
        }
        if (reader_.attached()) {
            result.memory = reader_.refresh();
            if (result.memory.freshnessAt() == ObservationFreshness::valid) {
                infiniteHealth_.apply(reader_);
                infiniteAmmo_.apply(reader_);
                aimbot_.apply(reader_);
            }
        }
    } else if (process.status == TargetStatus::notRunning && attachedPid_ != 0) {
        reader_.detach();
        attachedPid_ = 0;
        attachedExecutable_.clear();
    }
    log_.observe(result.status, result.pid, result.memory.status);
    return result;
}

bool LiveGameSession::writerAttached() const {
    return reader_.writable();
}

int runApplication() {
    const ApplicationWindow window;
    if (!window.ready()) {
        std::cerr << "ArenaCheat could not initialize its window\n";
        return 1;
    }
    const auto directory = window.directory();
    SessionLog log(directory);
    LiveGameSession session(directory, log);
    Menu menu(window.font(), session, log);
    menu.run();
    return 0;
}

} // namespace arena::cheat
