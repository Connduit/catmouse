#include "render.hpp"

#include <raylib.h>

#include <numbers>

namespace arena {
namespace {

Vector3 display(Vec3 vector) {
    return {vector.x, vector.y, vector.z};
}

void drawBox(Box box, Color fill, Color outline) {
    const Vector3 center = display((box.min + box.max) * 0.5f);
    const Vector3 size = display(box.max - box.min);
    DrawCubeV(center, size, fill);
    DrawCubeWiresV(center, size, outline);
}

} // namespace

void render(const Simulation& simulation) {
    const Player& player = simulation.player();
    const Weapon& weapon = simulation.weapon();
    const Camera3D camera{display(player.eye()), display(player.eye() + player.aim()),
                          {0, 1, 0}, 70, CAMERA_PERSPECTIVE};

    BeginDrawing();
    ClearBackground({30, 37, 47, 255});
    BeginMode3D(camera);
    for (const Box& solid : simulation.solids()) {
        const Color color = solid.max.y == 0 ? Color{87, 100, 110, 255} :
                            solid.max.y >= 6 ? Color{47, 61, 77, 255} : Color{120, 111, 94, 255};
        drawBox(solid, color, DARKGRAY);
    }
    for (int line = -14; line <= 14; ++line) {
        const float offset = static_cast<float>(line);
        DrawLine3D({offset, 0.01f, -14}, {offset, 0.01f, 14}, GRAY);
        DrawLine3D({-14, 0.01f, offset}, {14, 0.01f, offset}, GRAY);
    }
    int alive = player.life.alive() ? 1 : 0;
    for (const Bot& bot : simulation.bots()) {
        if (bot.life.alive()) {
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
    DrawRectangle(12, 12, 330, 118, {12, 16, 22, 220});
    DrawText(TextFormat("FPS %d    Entities %d / %d", GetFPS(),
                        alive,
                        static_cast<int>(simulation.bots().size()) + 1),
             24, 22, 17, RAYWHITE);
    DrawText(TextFormat("Pos    %+.2f  %+.2f  %+.2f", player.position.x, player.position.y,
                        player.position.z), 24, 47, 17, RAYWHITE);
    DrawText(TextFormat("Vel    %+.2f  %+.2f  %+.2f", player.velocity.x, player.velocity.y,
                        player.velocity.z), 24, 72, 17, RAYWHITE);
    DrawText(TextFormat("Yaw %+.1f    Pitch %+.1f", player.yaw * degrees, player.pitch * degrees),
             24, 97, 17, RAYWHITE);

    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangle(12, height - 55, 330, 43, {12, 16, 22, 220});
    DrawText(TextFormat("HP %d     AMMO %d / %d", player.life.health, weapon.rounds, weapon.reserve),
             24, height - 43, 20, RAYWHITE);
    const int x = width / 2;
    const int y = height / 2;
    if (player.life.alive()) {
        const Color crosshair = simulation.hitIndicator() > 0 ? LIME : RAYWHITE;
        DrawLine(x - 10, y, x - 3, y, crosshair);
        DrawLine(x + 3, y, x + 10, y, crosshair);
        DrawLine(x, y - 10, x, y - 3, crosshair);
        DrawLine(x, y + 3, x, y + 10, crosshair);
        if (weapon.reloadTime > 0) {
            DrawText("Reloading", x - 40, y + 24, 16, RAYWHITE);
        }
    } else {
        const char* label = TextFormat("Respawning in %.1f", player.life.respawnTime);
        DrawRectangle(0, 0, width, height, {12, 16, 22, 180});
        DrawText(label, x - MeasureText(label, 26) / 2, y - 13, 26, RAYWHITE);
    }
    EndDrawing();
}

} // namespace arena
