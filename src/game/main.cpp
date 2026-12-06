// Aim trainer: click the targets for 30 seconds. Press R to restart, Esc to quit.
// SDL2 handles window/input/rendering so the same code builds on Windows and Linux.
#include <SDL.h>

#include <cmath>
#include <cstdio>
#include <random>
#include <string>

#include "anticheat/anticheat.h"

namespace {
constexpr int W = 800, H = 520, R = 28, DURATION = 30;

struct Game {
    AntiCheat ac;
    std::mt19937 rng{std::random_device{}()};
    int x = 0, y = 0, score = 0, misses = 0;
    bool running = false;
    Clock::time_point end;
    Report report;

    void spawn() {
        x = std::uniform_int_distribution<int>(R, W - R)(rng);
        y = std::uniform_int_distribution<int>(R + 10, H - R)(rng);
        ac.onSpawn(Clock::now());
    }
    void newGame() {
        ac.start();
        score = misses = 0;
        end = Clock::now() + std::chrono::seconds(DURATION);
        running = true;
        spawn();
    }
    void click(int mx, int my) {
        if (!running) return;
        bool hit = (mx - x) * (mx - x) + (my - y) * (my - y) <= R * R;
        ac.onClick(Clock::now(), mx, my, hit);
        if (hit) { ++score; spawn(); } else ++misses;
    }
    void finish(SDL_Window* win) {
        running = false;
        ac.stop();
        report = ac.report();
        std::string msg = "Score: " + std::to_string(score) + "   Misses: " + std::to_string(misses) +
                          "\nAverage reaction: " + std::to_string(static_cast<int>(report.avgReactionMs)) + " ms" +
                          "\nAnti-cheat verdict: " + (report.suspicious ? "SUSPICIOUS" : "CLEAN");
        for (const auto& f : report.flags) msg += "\n  - " + f;
        if (!report.injectionCheckActive) msg += "\n(injected-input check not available on this platform)";
        msg += "\n\nPress R to play again.";
        std::puts(msg.c_str());
        SDL_ShowSimpleMessageBox(report.suspicious ? SDL_MESSAGEBOX_WARNING : SDL_MESSAGEBOX_INFORMATION,
                                 "Round over", msg.c_str(), win);
    }
};

void fillCircle(SDL_Renderer* r, int cx, int cy, int radius) {
    for (int dy = -radius; dy <= radius; ++dy) {
        int dx = static_cast<int>(std::sqrt(static_cast<double>(radius * radius - dy * dy)));
        SDL_RenderDrawLine(r, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}
}  // namespace

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* win = SDL_CreateWindow("Aim Trainer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, 0);
    SDL_Renderer* ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : nullptr;
    if (!win || !ren) {
        std::fprintf(stderr, "Window/renderer failed: %s\n", SDL_GetError());
        return 1;
    }

    Game game;
    game.newGame();
    bool quit = false;
    std::string lastTitle;
    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) quit = true;
            else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) game.click(e.button.x, e.button.y);
            else if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_r) game.newGame();
            else if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) quit = true;
        }
        if (game.running && Clock::now() >= game.end) game.finish(win);

        std::string title = "Aim Trainer";
        if (game.running) {
            double left = std::chrono::duration<double>(game.end - Clock::now()).count();
            title += "  |  Score " + std::to_string(game.score) + "  Misses " + std::to_string(game.misses) +
                     "  Time " + std::to_string(static_cast<int>(left > 0 ? left : 0)) + "s";
        } else {
            title += game.report.suspicious ? "  |  SUSPICIOUS - press R" : "  |  CLEAN - press R";
        }
        if (title != lastTitle) { SDL_SetWindowTitle(win, title.c_str()); lastTitle = title; }

        if (game.running) SDL_SetRenderDrawColor(ren, 16, 26, 29, 255);
        else if (game.report.suspicious) SDL_SetRenderDrawColor(ren, 80, 24, 20, 255);
        else SDL_SetRenderDrawColor(ren, 14, 60, 54, 255);
        SDL_RenderClear(ren);
        if (game.running) {
            SDL_SetRenderDrawColor(ren, 242, 183, 42, 255);
            fillCircle(ren, game.x, game.y, R);
        }
        SDL_RenderPresent(ren);
    }
    game.ac.stop();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
