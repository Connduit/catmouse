#include "render.hpp"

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

} // namespace

void render(const Simulation& simulation, Font hudFont)
{
    const Player& player = simulation.player();
    const Weapon& weapon = simulation.weapon();
    const Camera3D camera{display(player.eye()), display(player.eye() + player.aim()), {0, 1, 0}, 70, CAMERA_PERSPECTIVE};

    BeginDrawing();
    ClearBackground({30, 37, 47, 255});
    BeginMode3D(camera);
    for (const Box& solid : simulation.solids())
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
    for (const Bot& bot : simulation.bots())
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
    EndMode3D();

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

    DrawRectangle(12, 12, 358, 130, panel);
    drawLabel(TextFormat("FPS %d    Entities %d / %d", GetFPS(), alive,
                         static_cast<int>(simulation.bots().size()) + 1),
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

    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangle(12, height - 61, 358, 49, panel);
    drawLabel(TextFormat("HP %d     AMMO %d / %d", player.life.health, weapon.rounds, weapon.reserve),
              24, static_cast<float>(height - 50), 24);
    const int x = width / 2;
    const int y = height / 2;
    if (player.life.alive())
    {
        const Color crosshair = simulation.hitIndicator() > 0 ? LIME : RAYWHITE;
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
    EndDrawing();
}

} // namespace Arena
