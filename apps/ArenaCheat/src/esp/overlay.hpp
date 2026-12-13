#pragma once

#include "game/arena_game_state.hpp"
#include "process/process_manager.hpp"

#include <cstdint>
#include <optional>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace Arena::Cheat
{

class EspOverlay
{
  public:
    struct Box
    {
        int left{};
        int top{};
        int right{};
        int bottom{};
    };

    EspOverlay();
    ~EspOverlay();

    EspOverlay(const EspOverlay&) = delete;
    EspOverlay& operator=(const EspOverlay&) = delete;

    void update(const TargetProcess& process, const std::optional<ArenaGameState>& state,
                bool enabled, bool showSnaplines);

private:
    static LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, 
                                            LPARAM lParam);
    void draw(HDC deviceContext) const;
    void hide();

    HWND window_{};
    ATOM windowClass_{};
    std::vector<Box> boxes_;
    bool showSnaplines_{};
    int width_{};
    int height_{};
};

} // namespace Arena::Cheat
