#include "render.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Arena
{
namespace
{

Vector3 display(Vec3 vector)
{
    return {vector.x, vector.y, vector.z};
}

void drawBox(Box box, Color fill, Color outline)
{
    const Vector3 center = display((box.min + box.max) * 0.5f);
    const Vector3 size = display(box.max - box.min);
    DrawCubeV(center, size, fill);
    DrawCubeWiresV(center, size, outline);
}

void drawRadar(const ArenaWorld& world, int screenWidth, bool showDebugContacts)
{
    constexpr float size = 190.0f;
    constexpr float margin = 12.0f;
    constexpr float worldMinimum = -15.0f;
    constexpr float worldSize = 30.0f;
    const float left = std::max(12.0f, static_cast<float>(screenWidth) - size - margin);
    const float top = left < 445.0f ? 205.0f : margin;
    const Rectangle bounds{left, top, size, size};

    const auto mapPosition = [&](Vec3 position)
    {
        return Vector2{
            left + (position.x - worldMinimum) / worldSize * size,
            top + (position.z - worldMinimum) / worldSize * size};
    };
    const auto clampToRadar = [&](Vector2 position)
    {
        return Vector2{
            std::clamp(position.x, left + 4.0f, left + size - 4.0f),
            std::clamp(position.y, top + 4.0f, top + size - 4.0f)};
    };

    DrawRectangleRec(bounds, {10, 15, 22, 235});
    DrawRectangleLinesEx(bounds, 2.0f, {102, 210, 190, 190});
    for (int grid = 1; grid < 3; ++grid)
    {
        const float offset = size * grid / 3.0f;
        DrawLineV({left + offset, top}, {left + offset, top + size}, {70, 91, 105, 150});
        DrawLineV({left, top + offset}, {left + size, top + offset}, {70, 91, 105, 150});
    }

    for (const Box& solid : world.solids())
    {
        // The floor and ceiling do not provide useful information from above.
        if (solid.max.y <= 0.0f || solid.min.y >= 6.0f)
        {
            continue;
        }
        const Vector2 minimum = clampToRadar(mapPosition(solid.min));
        const Vector2 maximum = clampToRadar(mapPosition(solid.max));
        const Rectangle obstacle{
            std::min(minimum.x, maximum.x),
            std::min(minimum.y, maximum.y),
            std::max(2.0f, std::abs(maximum.x - minimum.x)),
            std::max(2.0f, std::abs(maximum.y - minimum.y))};
        DrawRectangleRec(obstacle, {112, 123, 132, 125});
    }

    const Player& player = world.player();
    const Vector2 playerPosition = clampToRadar(mapPosition(player.position));
    const Vector2 facingPosition = clampToRadar(mapPosition(player.position + player.aim() * 2.0f));
    DrawLineV(playerPosition, facingPosition, SKYBLUE);
    DrawCircleV(playerPosition, 5.0f, SKYBLUE);

    if (showDebugContacts)
    {
        for (const Bot& bot : world.bots())
        {
            if (!bot.life.alive())
            {
                continue;
            }
            const Vector2 botPosition = clampToRadar(mapPosition(bot.position));
            const Color botColor = world.visibleFromPlayer(bot) ? LIME : ORANGE;
            DrawCircleV(botPosition, 4.0f, botColor);
        }
    }

    DrawText("RADAR", static_cast<int>(left + 8), static_cast<int>(top + 7), 12, RAYWHITE);
}

} // namespace

void render(const ArenaWorld& world, Font hudFont, const RenderOptions& options)
{
    const Player& player = world.player();
    const Weapon& weapon = world.weapon();
    const Camera3D camera{display(player.eye()), display(player.eye() + player.aim()), {0, 1, 0}, 70, CAMERA_PERSPECTIVE};

    BeginDrawing();
    ClearBackground({30, 37, 47, 255});
    BeginMode3D(camera);
    for (const Box& solid : world.solids())
    {
        const Color color = solid.max.y == 0 ? Color{87, 100, 110, 255} : solid.max.y >= 6 ? Color{47, 61, 77, 255}
                                                                                           : Color{120, 111, 94, 255};
        drawBox(solid, color, DARKGRAY);
    }
    for (int line = -14; line <= 14; ++line)
    {
        const float offset = static_cast<float>(line);
        DrawLine3D({offset, 0.01f, -14}, {offset, 0.01f, 14}, GRAY);
        DrawLine3D({-14, 0.01f, offset}, {14, 0.01f, offset}, GRAY);
    }
    int alive = player.life.alive() ? 1 : 0;
    for (const Bot& bot : world.bots())
    {
        if (bot.life.alive())
        {
            ++alive;
            drawBox(bot.bounds(), bot.patrolDistance > 0 ? ORANGE : MAROON, DARKBROWN);
            const Box bounds = bot.bounds();
            const float healthWidth = (bounds.max.x - bounds.min.x) * bot.life.health / 100.0f;
            DrawCube({bounds.min.x + healthWidth / 2, bounds.max.y + 0.15f, bot.position.z},
                     healthWidth, 0.06f, 0.06f, LIME);
        }
    }
    if (options.showDebugGeometry)
    {
        for (const Bot& bot : world.bots())
        {
            if (bot.life.alive())
            {
                DrawLine3D(display(player.eye()), display(bot.position + Vec3{0, 1.3f, 0}),
                           world.visibleFromPlayer(bot) ? GREEN : RED);
                DrawCubeWiresV(display(bot.bounds().min + (bot.bounds().max - bot.bounds().min) * 0.5f),
                               display(bot.bounds().max - bot.bounds().min), YELLOW);
            }
        }
    }
    EndMode3D();

    drawRadar(world, GetScreenWidth(), options.showDebugGeometry);

    constexpr float degrees = 180.0f / std::numbers::pi_v<float>;
    constexpr float letterSpacing = 0.5f;
    constexpr Color panel = {12, 16, 22, 235};
    const auto drawLabel = [&](const char* label, float x, float y, float size)
    {
        DrawTextEx(hudFont, label, {x, y}, size, letterSpacing, RAYWHITE);
    };
    const auto labelWidth = [&](const char* label, float size)
    {
        return MeasureTextEx(hudFont, label, size, letterSpacing).x;
    };

    DrawRectangle(12, 12, 420, 190, panel);
    drawLabel(TextFormat("FPS %d    Entities %d / %d", GetFPS(), alive,
                         static_cast<int>(world.bots().size()) + 1),
              24, 23, 20);
    drawLabel(TextFormat("Pos    %+.2f  %+.2f  %+.2f", player.position.x, player.position.y,
                         player.position.z),
              24, 51, 20);
    drawLabel(TextFormat("Vel    %+.2f  %+.2f  %+.2f", player.velocity.x, player.velocity.y,
                         player.velocity.z),
              24, 79, 20);
    drawLabel(TextFormat("Yaw %+.1f    Pitch %+.1f    Roll %+.1f",
                         player.yaw * degrees, player.pitch * degrees, player.roll * degrees),
              24, 107, 20);
    drawLabel(TextFormat("F3 debug   F5 reset   F10 pause   Tick drops %u",
                         options.droppedSimulationTicks),
              24, 135, 16);
    const int totalSeconds = static_cast<int>(options.remainingSeconds);
    drawLabel(TextFormat("Kills %u / %u    Time %02d:%02d",
                         options.kills, options.killTarget,
                         totalSeconds / 60, totalSeconds % 60),
              24, 159, 20, LIME);

    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangle(12, height - 61, 358, 49, panel);
    drawLabel(TextFormat("HP %d     AMMO %d / %d", player.life.health, weapon.rounds, weapon.reserve),
              24, static_cast<float>(height - 50), 24);
    const int x = width / 2;
    const int y = height / 2;
    if (player.life.alive())
    {
        const Color crosshair = world.hitIndicator() > 0 ? LIME : RAYWHITE;
        DrawLine(x - 10, y, x - 3, y, crosshair);
        DrawLine(x + 3, y, x + 10, y, crosshair);
        DrawLine(x, y - 10, x, y - 3, crosshair);
        DrawLine(x, y + 3, x, y + 10, crosshair);
        if (weapon.reloadTime > 0)
        {
            constexpr float size = 20;
            const float textWidth = labelWidth("Reloading", size);
            const float left = x - textWidth / 2;
            DrawRectangleRec({left - 8, static_cast<float>(y + 20), textWidth + 16, 28}, panel);
            drawLabel("Reloading", left, static_cast<float>(y + 24), size);
        }
    }
    else
    {
        const char* label = TextFormat("Respawning in %.1f", player.life.respawnTime);
        DrawRectangle(0, 0, width, height, {12, 16, 22, 180});
        drawLabel(label, x - labelWidth(label, 28) / 2, static_cast<float>(y - 14), 28);
    }
    if (options.paused)
    {
        DrawRectangle(0, 0, width, height, {12, 16, 22, 180});
        const char* label = "PAUSED  (F10 to resume)";
        drawLabel(label, x - labelWidth(label, 28) / 2, static_cast<float>(y - 14), 28);
    }
    EndDrawing();
}

} // namespace Arena
