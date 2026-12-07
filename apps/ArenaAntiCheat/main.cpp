#include "anti_cheat_status.hpp"
#include "arena_lab_monitor.hpp"
#include "integrity.hpp"
#include "runtime_checks.hpp"

#include <raylib.h>

#include <array>
#include <deque>
#include <iomanip>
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

enum Category { executable, runtime, modules, health, ammunition, lifecycle, categoryCount };

constexpr std::array names{"Executable integrity", "Runtime integrity", "Module integrity",
                           "Health integrity", "Ammunition integrity", "Anti-cheat lifecycle"};

struct Check {
    bool enabled{true};
    unsigned count{};
    arena::CheckState state{arena::CheckState::unavailable};
    std::string lastFinding;
    bool sampled{};
};

const char* describe(arena::CheckState state) {
    using enum arena::CheckState;
    switch (state) {
    case unavailable: return "Unavailable";
    case baseline: return "Baseline captured";
    case normal: return "Checks passed";
    case suspicious: return "Suspicious";
    }
    return "Unavailable";
}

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
        resetTarget();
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
        publish(checks[lifecycle].enabled ? "monitoring" : "stopped");

        const auto current = monitor_.observe();
        const bool changed = target != current;
        if (changed) {
            resetTarget();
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
        if (target.status != arena::TargetStatus::detected) {
            return;
        }
        if (checks[executable].enabled) {
            const auto result = arena::verifyExecutable(target.executable);
            using enum arena::Integrity;
            if (result != integrity && result != mismatch) {
                record("executable", result == verified ? "INFO" : "WARN", describe(result));
            }
            integrity = result;
            if (result == mismatch) {
                report(executable, {arena::CheckState::suspicious, "SHA-256 from build manifest",
                                     "Executable hash mismatch", "On-disk digest differs"});
            } else {
                report(executable, {result == verified ? arena::CheckState::normal
                                                       : arena::CheckState::unavailable});
            }
        }
        auto snapshot = arena::sampleProcess(target.pid, target.executable,
                                             checks[modules].enabled, checks[runtime].enabled);
        if (checks[runtime].enabled) {
            report(runtime, runtime_.inspect(std::move(snapshot.code)));
        }
        if (checks[modules].enabled) {
            const auto changes = modules_.inspect(std::move(snapshot.modules), trustedRoots_);
            for (const auto& module : changes.loaded) {
                record("modules", "INFO", "Module loaded", module);
            }
            for (const auto& module : changes.unloaded) {
                record("modules", "INFO", "Module unloaded", module);
            }
            report(modules, changes.finding);
        }
        if (checks[health].enabled || checks[ammunition].enabled || checks[lifecycle].enabled) {
            const auto sample = arena::readTelemetry(
                arena::telemetryPath(target.executable.parent_path(), target.pid));
            report(health, sample ? arena::checkHealth(*sample) : arena::Finding{});
            report(ammunition, sample ? arena::checkAmmo(*sample) : arena::Finding{});
            report(lifecycle, sample && !heartbeatFailed_ && statusPath_.parent_path() ==
                                      target.executable.parent_path()
                                  ? arena::checkHeartbeat(*sample) : arena::Finding{});
        }
    }

    void toggle(Category category) {
        auto& check = checks[category];
        check.enabled = !check.enabled;
        check.state = arena::CheckState::unavailable;
        check.lastFinding.clear();
        check.sampled = false;
        if (category == executable) {
            integrity = arena::Integrity::unchecked;
        }
        if (category == lifecycle && !check.enabled && active) {
            publish("stopped");
        }
    }

    bool logAvailable() const { return static_cast<bool>(log_); }

    bool active{};
    double started{};
    int violations{};
    arena::TargetObservation target;
    arena::Integrity integrity{arena::Integrity::unchecked};
    std::deque<Event> events;
    std::array<Check, categoryCount> checks;

private:
    void resetTarget() {
        integrity = arena::Integrity::unchecked;
        runtime_ = {};
        modules_ = {};
        for (auto& check : checks) {
            check.state = arena::CheckState::unavailable;
            check.lastFinding.clear();
            check.sampled = false;
        }
    }

    void report(Category category, const arena::Finding& finding) {
        auto& check = checks[category];
        if (!check.enabled) {
            return;
        }
        if (category != executable && finding.state != arena::CheckState::suspicious &&
            (!check.sampled || check.state != finding.state)) {
            record(names[category], "INFO", describe(finding.state));
        }
        check.sampled = true;
        check.state = finding.state;
        if (finding.state == arena::CheckState::normal) {
            check.lastFinding.clear();
        }
        if (finding.state != arena::CheckState::suspicious) {
            return;
        }
        const auto key = category == lifecycle || category == modules ? finding.observed : finding.reason;
        if (key == check.lastFinding) {
            return;
        }
        check.lastFinding = key;
        ++check.count;
        ++violations;
        record(names[category], "SUSPICIOUS", finding.reason, target.executable,
               finding.expected, finding.observed);
    }

    void record(const char* category, const char* severity, std::string message,
                const std::filesystem::path& executable = {},
                const std::string& expected = {}, const std::string& observed = {}) {
        const auto timestamp = arena::unixMilliseconds();
        log_ << "unix_ms=" << timestamp << " category=" << std::quoted(category) << " severity=" << severity
             << " reason=" << std::quoted(message);
        if (!expected.empty() || !observed.empty()) {
            log_ << " expected=" << std::quoted(expected) << " observed=" << std::quoted(observed);
        }
        if (!executable.empty()) {
            log_ << " executable=" << executable;
        }
        log_ << std::endl;
        events.push_front({std::string(category) + " | " + message, std::string_view(severity) != "INFO"});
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
    arena::RuntimeCheck runtime_;
    arena::ModuleCheck modules_;
    arena::ModuleSet trustedRoots_{arena::systemModuleRoots()};
    double nextPoll_{};
    bool heartbeatFailed_{};
};

void label(Font font, const char* value, float x, float y, float size, Color color = text) {
    DrawTextEx(font, value, {x, y}, size, 0.5f, color);
}

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(690, 686, "ArenaAntiCheat v0.2");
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
    constexpr Rectangle toggle{473, 27, 190, 42};
    constexpr float rowStart = 213;
    constexpr float rowHeight = 36;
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
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            for (int i = 0; i < categoryCount; ++i) {
                const Rectangle button{589, rowStart + i * rowHeight, 66, 29};
                if (CheckCollisionPointRec(GetMousePosition(), button)) {
                    watch.toggle(static_cast<Category>(i));
                }
            }
        }
        watch.update(now);
        BeginDrawing();
        ClearBackground(background);
        label(font, "ArenaAntiCheat v0.2", 24, 23, 32);
        label(font, watch.active ? "Monitoring active" : "Monitoring stopped", 25, 63, 19,
              watch.active ? accent : muted);
        DrawRectangleRounded(toggle, 0.25f, 8, watch.active ? panel : accent);
        label(font, watch.active ? "Stop monitoring" : "Start monitoring", 489, 38, 19,
              watch.active ? text : background);

        DrawRectangleRounded({24, 95, 642, 104}, 0.12f, 8, panel);
        const char* targetStatus = "ArenaLab not detected";
        if (!watch.active) {
            targetStatus = "ArenaLab monitoring paused";
        } else if (watch.target.status == arena::TargetStatus::detected) {
            targetStatus = TextFormat("ArenaLab running  |  PID %u", watch.target.pid);
        } else if (watch.target.status == arena::TargetStatus::scanUnavailable) {
            targetStatus = "ArenaLab process query unavailable";
        }
        label(font, targetStatus, 39, 108, 20);
        const auto executableName = watch.target.executable.u8string();
        const auto pathText = std::string(executableName.begin(), executableName.end());
        BeginScissorMode(39, 138, 607, 22);
        label(font, pathText.empty() || !watch.active ? "Executable path unavailable" : pathText.c_str(),
              39, 138, 16, muted);
        EndScissorMode();
        label(font, TextFormat("Duration %ds  |  Suspicious events %d",
                               static_cast<int>(watch.active ? now - watch.started : 0), watch.violations),
              39, 171, 18, muted);

        for (int i = 0; i < categoryCount; ++i) {
            const float y = rowStart + i * rowHeight;
            const auto& check = watch.checks[i];
            DrawRectangleRounded({24, y, 642, 29}, 0.22f, 8, panel);
            label(font, names[i], 39, y + 5, 17);
            const char* status = !check.enabled ? "Disabled" : !watch.active ? "Paused"
                : i == executable && watch.target.status == arena::TargetStatus::detected
                    ? describe(watch.integrity) : describe(check.state);
            label(font, status, 242, y + 6, 16,
                  check.enabled && watch.active && check.state == arena::CheckState::suspicious
                      ? ORANGE : muted);
            label(font, TextFormat("%u", check.count), 552, y + 5, 17);
            DrawRectangleRounded({589, y, 66, 29}, 0.22f, 8, check.enabled ? accent : muted);
            label(font, check.enabled ? "On" : "Off", 612, y + 5, 17, background);
        }

        label(font, "Recent security events", 25, 443, 22);
        if (!watch.logAvailable()) {
            label(font, "Log file unavailable", 489, 446, 17, ORANGE);
        }
        BeginScissorMode(25, 478, 639, 150);
        float y = 478;
        for (const auto& event : watch.events) {
            label(font, event.title.c_str(), 25, y, 17, event.warning ? ORANGE : muted);
            y += 26;
        }
        EndScissorMode();
        EndDrawing();
    }
    watch.stop();
    UnloadFont(font);
    CloseWindow();
}
