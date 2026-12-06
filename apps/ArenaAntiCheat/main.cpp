#include "anti_cheat_status.hpp"
#include "arena_lab_monitor.hpp"
#include "integrity.hpp"

#include <raylib.h>

#include <deque>
#include <iostream>

namespace {

constexpr Color background{17, 23, 32, 255};
constexpr Color panel{29, 38, 51, 255};
constexpr Color text{234, 242, 248, 255};
constexpr Color muted{162, 180, 196, 255};
constexpr Color accent{125, 225, 189, 255};

const char* describe(arena::Integrity integrity) {
    using enum arena::Integrity;
    switch (integrity) {
    case unchecked: return "Awaiting ArenaLab";
    case verified: return "SHA-256 matches build manifest";
    case mismatch: return "Executable hash mismatch";
    case manifestUnavailable: return "Manifest missing or invalid";
    case executableUnavailable: return "Cannot read executable";
    }
    return "Unavailable";
}

struct Event {
    std::string title;
    bool warning;
};

class Watch {
public:
    explicit Watch(const std::filesystem::path& directory)
        : log_(directory / "ArenaAntiCheat.log", std::ios::app),
          monitor_(directory, std::clog), statusPath_(directory / arena::antiCheatStatusFile) {}

    void start(double now) {
        active = true;
        started = now;
        nextPoll_ = now;
        target = {};
        integrity = arena::Integrity::unchecked;
        record("lifecycle", "INFO", "Monitoring started");
    }

    void stop() {
        if (active) {
            active = false;
            publish("stopped");
            record("lifecycle", "INFO", "Monitoring stopped");
        }
    }

    void update(double now) {
        if (!active || now < nextPoll_) {
            return;
        }
        nextPoll_ = now + 1;
        publish("monitoring");

        const auto current = monitor_.observe();
        const bool changed = target != current;
        if (changed) {
            if (target.status == arena::TargetStatus::detected) {
                record("process", "INFO", "ArenaLab no longer observed (PID " +
                                          std::to_string(target.pid) + ")");
            }
            if (current.status == arena::TargetStatus::detected) {
                record("process", "INFO", "ArenaLab detected (PID " +
                                          std::to_string(current.pid) + ")", current.executable);
            } else if (current.status == arena::TargetStatus::scanUnavailable) {
                record("process", "WARN", "Process query unavailable");
            }
        }
        target = current;
        using enum arena::Integrity;
        const auto result = target.status == arena::TargetStatus::detected
            ? arena::verifyExecutable(target.executable) : unchecked;
        if (result != unchecked && (changed || result != integrity)) {
            if (result == mismatch) {
                ++violations;
            }
            record("integrity", result == mismatch ? "VIOLATION" : result == verified ? "INFO" : "WARN",
                   describe(result));
        }
        integrity = result;
    }

    bool logAvailable() const { return static_cast<bool>(log_); }

    bool active{};
    double started{};
    int violations{};
    arena::TargetObservation target;
    arena::Integrity integrity{arena::Integrity::unchecked};
    std::deque<Event> events;

private:
    void record(const char* category, const char* severity, std::string message,
                const std::filesystem::path& executable = {}) {
        const auto timestamp = arena::unixMilliseconds();
        log_ << "unix_ms=" << timestamp << " category=" << category << " severity=" << severity
             << " message=" << message;
        if (!executable.empty()) {
            log_ << " executable=" << executable;
        }
        log_ << std::endl;
        events.push_front({std::move(message), std::string_view(severity) != "INFO"});
        if (events.size() > 5) {
            events.pop_back();
        }
    }

    void publish(const char* state) {
        auto temporary = statusPath_;
        temporary += ".tmp";
        std::error_code error;
        std::ofstream output(temporary, std::ios::trunc);
        output << "arena-status-v1 " << state << ' ' << arena::unixMilliseconds() << '\n';
        output.close();
        if (output) {
            std::filesystem::rename(temporary, statusPath_, error);
        }
        const bool failed = !output || static_cast<bool>(error);
        if (failed != heartbeatFailed_) {
            record("lifecycle", failed ? "WARN" : "INFO",
                   failed ? "Could not publish monitoring status" : "Monitoring status publication restored");
            heartbeatFailed_ = failed;
        }
    }

    std::ofstream log_;
    arena::ArenaLabMonitor monitor_;
    std::filesystem::path statusPath_;
    double nextPoll_{};
    bool heartbeatFailed_{};
};

void label(Font font, const char* value, float x, float y, float size, Color color = text) {
    DrawTextEx(font, value, {x, y}, size, 0.5f, color);
}

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(570, 468, "ArenaAntiCheat");
    if (!IsWindowReady()) {
        return 1;
    }
    SetTargetFPS(30);
    const std::string directory = GetApplicationDirectory();
    const auto path = std::filesystem::path(std::u8string(directory.begin(), directory.end()));
    const auto fontPath = directory + "assets/AtkinsonHyperlegible-Regular.ttf";
    const Font font = LoadFontEx(fontPath.c_str(), 32, nullptr, 0);
    if (font.texture.id != GetFontDefault().texture.id) {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }
    Watch watch(path);
    constexpr Rectangle toggle{353, 27, 190, 42};
    while (!WindowShouldClose()) {
        const double now = GetTime();
        if ((IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
             CheckCollisionPointRec(GetMousePosition(), toggle)) || IsKeyPressed(KEY_SPACE)) {
            if (watch.active) {
                watch.stop();
            } else {
                watch.start(now);
            }
        }
        watch.update(now);
        BeginDrawing();
        ClearBackground(background);
        label(font, "ArenaAntiCheat", 24, 23, 32);
        label(font, watch.active ? "Monitoring active" : "Monitoring stopped", 25, 63, 19,
              watch.active ? accent : muted);
        DrawRectangleRounded(toggle, 0.25f, 8, watch.active ? panel : accent);
        label(font, watch.active ? "Stop monitoring" : "Start monitoring", 369, 38, 19,
              watch.active ? text : background);

        DrawRectangleRounded({24, 95, 522, 157}, 0.12f, 8, panel);
        const char* targetStatus = "ArenaLab not detected";
        if (!watch.active) {
            targetStatus = "ArenaLab monitoring paused";
        } else if (watch.target.status == arena::TargetStatus::detected) {
            targetStatus = TextFormat("ArenaLab running  |  PID %u", watch.target.pid);
        } else if (watch.target.status == arena::TargetStatus::scanUnavailable) {
            targetStatus = "ArenaLab process query unavailable";
        }
        label(font, targetStatus, 39, 108, 20);
        const auto executable = watch.target.executable.u8string();
        const auto pathText = std::string(executable.begin(), executable.end());
        BeginScissorMode(39, 138, 491, 22);
        label(font, pathText.empty() || !watch.active ? "Executable path unavailable" : pathText.c_str(),
              39, 138, 16, muted);
        EndScissorMode();
        label(font, watch.active ? describe(watch.integrity) : "Integrity monitoring paused", 39, 170,
              19, watch.integrity == arena::Integrity::mismatch && watch.active ? ORANGE : text);
        label(font, TextFormat("Duration %ds  |  Violations %d",
                               static_cast<int>(watch.active ? now - watch.started : 0), watch.violations),
              39, 212, 18, muted);

        label(font, "Recent security events", 25, 271, 22);
        if (!watch.logAvailable()) {
            label(font, "Log file unavailable", 374, 274, 17, ORANGE);
        }
        float y = 307;
        for (const auto& event : watch.events) {
            label(font, event.title.c_str(), 25, y, 17, event.warning ? ORANGE : muted);
            y += 26;
        }
        EndDrawing();
    }
    watch.stop();
    UnloadFont(font);
    CloseWindow();
}
