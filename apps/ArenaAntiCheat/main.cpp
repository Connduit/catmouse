#include "watch.hpp"

#include <raylib.h>

namespace
{

using namespace Arena::anticheat;

constexpr Color background{17, 23, 32, 255};
constexpr Color panel{29, 38, 51, 255};
constexpr Color text{234, 242, 248, 255};
constexpr Color muted{162, 180, 196, 255};
constexpr Color accent{125, 225, 189, 255};

void label(Font font, const char* value, float x, float y, float size, Color color = text)
{
    DrawTextEx(font, value, {x, y}, size, 0.5f, color);
}

} // namespace

int main()
{
    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(690, 686, "ArenaAntiCheat v0.2");
    if (!IsWindowReady())
    {
        return 1;
    }
    SetTargetFPS(30);
    const std::string directory = GetApplicationDirectory();
    const auto path = std::filesystem::path(std::u8string(directory.begin(), directory.end()));
    const auto fontPath = directory + "assets/AtkinsonHyperlegible-Regular.ttf";
    const Font font = LoadFontEx(fontPath.c_str(), 32, nullptr, 0);
    if (font.texture.id != GetFontDefault().texture.id)
    {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }
    Watch watch(path);
    constexpr Rectangle toggle{473, 27, 190, 42};
    constexpr float rowStart = 213;
    constexpr float rowHeight = 36;
    constexpr Rectangle tab{24, 640, 248, 31};
    constexpr Rectangle behaviorToggle{589, 214, 66, 29};
    bool behaviorTab = false;
    while (!WindowShouldClose())
    {
        const double now = GetTime();
        if ((IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
             CheckCollisionPointRec(GetMousePosition(), toggle)) ||
            IsKeyPressed(KEY_SPACE))
        {
            if (watch.active)
            {
                watch.stop();
            }
            else
            {
                watch.start(now);
            }
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), tab))
        {
            behaviorTab = !behaviorTab;
        }
        else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && behaviorTab)
        {
            if (CheckCollisionPointRec(GetMousePosition(), behaviorToggle))
            {
                watch.toggleBehavior();
            }
        }
        else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            for (int i = 0; i < CATEGORY_COUNT; ++i)
            {
                const Rectangle button{589, rowStart + i * rowHeight, 66, 29};
                if (CheckCollisionPointRec(GetMousePosition(), button))
                {
                    watch.toggle(static_cast<CATEGORY>(i));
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
        const char* targetStatus = "ArenaGame not detected";
        if (!watch.active)
        {
            targetStatus = "ArenaGame monitoring paused";
        }
        else if (watch.target.status == Arena::TARGET_STATUS::DETECTED)
        {
            targetStatus = TextFormat("ArenaGame running  |  PID %u", watch.target.pid);
        }
        else if (watch.target.status == Arena::TARGET_STATUS::SCAN_UNAVAILABLE)
        {
            targetStatus = "ArenaGame process query unavailable";
        }
        label(font, targetStatus, 39, 108, 20);
        const auto executableName = watch.target.executable.u8string();
        const auto pathText = std::string(executableName.begin(), executableName.end());
        BeginScissorMode(39, 138, 607, 22);
        label(font, pathText.empty() || !watch.active ? "Executable path unavailable" : pathText.c_str(),
              39, 138, 16, muted);
        EndScissorMode();
        label(font, TextFormat("Duration %ds  |  Suspicious events %d", static_cast<int>(watch.active ? now - watch.started : 0), watch.violations),
              39, 171, 18, muted);
        const auto score = watch.score();
        label(font, TextFormat("Evidence score %u/100  | Confidence %u%%", score.score, score.confidence),
              39, 187, 15, score.score >= 60 ? ORANGE : muted);

        if (behaviorTab)
        {
            const auto& report = watch.behaviorSummary;
            const auto& stats = report.stats;
            const bool hasScore = watch.active && watch.behaviorEnabled && watch.behaviorAvailable &&
                                  report.status != Arena::BEHAVIOR_STATUS::INSUFFICIENT;
            DrawRectangleRounded({24, 209, 642, 216}, 0.12f, 8, panel);
            label(font, "Behavioral analysis", 39, 218, 21);
            label(font, watch.behaviorStatus(), 285, 220, 17,
                  hasScore && report.status == Arena::BEHAVIOR_STATUS::SUSPICIOUS ? ORANGE : muted);
            DrawRectangleRounded(behaviorToggle, 0.22f, 8, watch.behaviorEnabled ? accent : muted);
            label(font, watch.behaviorEnabled ? "On" : "Off", 612, 220, 17, background);
            label(font, TextFormat("Samples %llu  |  Suspicious windows %u", static_cast<unsigned long long>(watch.behaviorSamples()), watch.behavioralEvents), 39, 254, 17);
            label(font, hasScore ? TextFormat("Research score %u / 100", report.score) : "Research score unavailable",
                  39, 279, 17);
            label(font, TextFormat("Aim speed %.0f mean / %.0f peak deg/s  |  Peak accel %.0f deg/s^2", stats.meanSpeed, stats.peakSpeed, stats.peakAcceleration), 39, 306, 16, muted);
            label(font, TextFormat("Acquisitions %llu  |  %.0f ms mean  |  Directness %.0f%%  |  Switches %llu", static_cast<unsigned long long>(stats.acquisitions), stats.meanAcquisitionMs, 100 * stats.meanDirectness, static_cast<unsigned long long>(stats.switches)), 39, 331, 16, muted);
            const auto tracking = stats.trackingSeconds
                                      ? std::string(TextFormat("Tracking %.0f%% over %.1fs", 100 * stats.trackingRatio,
                                                               stats.trackingSeconds))
                                      : "Tracking unavailable";
            const auto accuracy = stats.shots
                                      ? std::string(TextFormat("Shot accuracy %.0f%% (%llu/%llu)", 100.0 * stats.hits / stats.shots,
                                                               static_cast<unsigned long long>(stats.hits),
                                                               static_cast<unsigned long long>(stats.shots)))
                                      : "Shot accuracy unavailable";
            label(font, (tracking + "  |  " + accuracy).c_str(), 39, 356, 16, muted);
            label(font, "Headshot data unavailable", 39, 383, 16, muted);
            float y = 437;
            BeginScissorMode(25, 436, 639, 192);
            if (hasScore)
            {
                for (const auto& observation : report.observations)
                {
                    label(font, observation.c_str(), 38, y, 16, muted);
                    y += 19;
                }
            }
            label(font, "Recent behavioral events", 25, y + 4, 21);
            y += 34;
            for (const auto& event : watch.recentBehavior)
            {
                label(font, event.title.c_str(), 25, y, 16, event.warning ? ORANGE : muted);
                y += 21;
            }
            EndScissorMode();
        }
        else
        {
            for (int i = 0; i < CATEGORY_COUNT; ++i)
            {
                const float y = rowStart + i * rowHeight;
                const auto& check = watch.checks[i];
                DrawRectangleRounded({24, y, 642, 29}, 0.22f, 8, panel);
                label(font, names[i], 39, y + 5, 17);
                const char* status = !check.enabled ? "Disabled" : !watch.active                                                         ? "Paused"
                                                               : i == EXECUTABLE && watch.target.status == Arena::TARGET_STATUS::DETECTED ? describe(watch.integrity)
                                                                                                                                         : describe(check.state);
                label(font, status, 242, y + 6, 16,
                      check.enabled && watch.active && check.state == Arena::CHECK_STATE::SUSPICIOUS
                          ? ORANGE
                          : muted);
                label(font, TextFormat("%u", check.count), 552, y + 5, 17);
                DrawRectangleRounded({589, y, 66, 29}, 0.22f, 8, check.enabled ? accent : muted);
                label(font, check.enabled ? "On" : "Off", 612, y + 5, 17, background);
            }

            label(font, "Recent security events", 25, 443, 22);
            if (!watch.logAvailable())
            {
                label(font, "Log file unavailable", 489, 446, 17, ORANGE);
            }
            BeginScissorMode(25, 478, 639, 150);
            float y = 478;
            for (const auto& event : watch.events)
            {
                label(font, event.title.c_str(), 25, y, 17, event.warning ? ORANGE : muted);
                y += 26;
            }
            EndScissorMode();
        }
        DrawRectangleRounded(tab, 0.22f, 8, panel);
        label(font, behaviorTab ? "Show integrity checks" : "Show behavioral analysis", 36, 646, 17, accent);
        EndDrawing();
    }
    watch.stop();
    UnloadFont(font);
    CloseWindow();
}
