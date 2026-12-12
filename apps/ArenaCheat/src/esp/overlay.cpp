#include "overlay.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace Arena::Cheat
{
namespace
{
constexpr char windowClassName[] = "ArenaCheatEspOverlay";
constexpr float fieldOfViewDegrees = 70.0f;
constexpr float eyeHeight = 1.55f;
constexpr float botRadius = 0.42f;
constexpr float botHeight = 1.65f;
constexpr COLORREF background = RGB(0, 0, 0);
constexpr COLORREF transparentColor = RGB(1, 2, 3);

struct ProjectedPoint
{
    float x{};
    float y{};
    float depth{};
};

HWND findWindowForProcess(std::uint32_t pid)
{
    struct Search
    {
        std::uint32_t pid;
        HWND result{};
    } search{pid};

    EnumWindows(
        [](HWND window, LPARAM parameter)
        {
            auto& search = *reinterpret_cast<Search*>(parameter);
            DWORD windowPid{};
            GetWindowThreadProcessId(window, &windowPid);
            if (windowPid == search.pid && IsWindowVisible(window) &&
                GetWindow(window, GW_OWNER) == nullptr)
            {
                search.result = window;
                return FALSE;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&search));
    return search.result;
}

bool projectPoint(Vec3 point, const Arena::PlayerState& player, int width, int height,
                  ProjectedPoint& result)
{
    const float yaw = player.yaw;
    const float pitch = player.pitch;
    const float cosPitch = std::cos(pitch);
    const Vec3 forward{std::sin(yaw) * cosPitch, std::sin(pitch),
                       -std::cos(yaw) * cosPitch};
    const Vec3 right{std::cos(yaw), 0.0f, std::sin(yaw)};
    const Vec3 up{right.y * forward.z - right.z * forward.y,
                  right.z * forward.x - right.x * forward.z,
                  right.x * forward.y - right.y * forward.x};
    const Vec3 camera = player.position + Vec3{0.0f, eyeHeight, 0.0f};
    const Vec3 relative = point - camera;
    const float viewX = relative.x * right.x + relative.y * right.y + relative.z * right.z;
    const float viewY = relative.x * up.x + relative.y * up.y + relative.z * up.z;
    const float depth = 
        relative.x * forward.x + relative.y * forward.y + relative.z * forward.z;
    if (depth <= 0.01f)
    {
        return false;
    }

    const float focalLength = 
        static_cast<float>(height) /
        (2.0f * std::tan(fieldOfViewDegrees * std::numbers::pi / 360.0f));
    result = {
        static_cast<float>(width) * 0.5f + viewX * focalLength / depth,
        static_cast<float>(height) * 0.5f - viewY * focalLength / depth,
        depth,
    };
    return true;
}

std::optional<EspOverlay::Box> projectBot(const Arena::BotState& bot,
                                          const Arena::PlayerState& player, int width,
                                          int height)
{
    EspOverlay::Box box{
        width,
        height,
        0,
        0
    };
    bool projected = false;
    for (const float x : {-botRadius, botRadius})
    {
        for (const float y : {0.0f, botHeight})
        {
            for (const float z : {-botRadius, botRadius})
            {
                ProjectedPoint point;
                if (!projectPoint(bot.position + Vec3{x, y, z}, player, width, height, point))
                {
                    continue;
                }
                projected = true;
                box.left = (std::min)(box.left, static_cast<int>(std::floor(point.x)));
                box.top = (std::min)(box.top, static_cast<int>(std::floor(point.y)));
                box.right = (std::max)(box.right, static_cast<int>(std::ceil(point.x)));
                box.bottom = (std::max)(box.bottom, static_cast<int>(std::ceil(point.y)));
            }
        }
    }
    if (!projected || box.right <= 0 || box.left >= width || box.bottom <= 0 ||
        box.top >= height)
    {
        return std::nullopt;
    }
    box.left = (std::max)(0, box.left);
    box.top = (std::max)(0, box.top);
    box.right = (std::min)(width, box.right);
    box.bottom = (std::min)(height, box.bottom);
    return box;
}                                

} // namespace

EspOverlay::EspOverlay()
{
    const HINSTANCE instance = GetModuleHandleA(nullptr);
    WNDCLASSA windowClass{};
    windowClass.hInstance = instance;
    windowClass.lpfnWndProc = &EspOverlay::windowProcedure;
    windowClass.lpszClassName = windowClassName;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass_ = RegisterClassA(&windowClass);
    if (windowClass_ == 0)
    {
        return;
    }

    window_ = CreateWindowExA(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        windowClassName, "ArenaCheat ESP", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, instance,
        this);
    if (window_)
    {
        SetLayeredWindowAttributes(window_, transparentColor, 0, LWA_COLORKEY);
    }
}

EspOverlay::~EspOverlay()
{
    if (window_)
    {
        DestroyWindow(window_);
    }
    if (windowClass_)
    {
        UnregisterClassA(windowClassName, GetModuleHandleW(nullptr));
    }
}


void EspOverlay::update(const TargetProcess &target, 
                        const std::optional<ArenaGameState> &state, bool enabled,
                        bool showSnaplines)
{
    if (!window_ || !enabled || target.status != TARGET_STATUS::DETECTED || !state)
    {
        hide();
        return;
    }

    const HWND targetWindow = findWindowForProcess(target.pid);
    if (!targetWindow)
    {
        hide();
        return;
    }

    RECT client{};
    if (!GetClientRect(targetWindow, &client) || client.right <= 0 || client.bottom <= 0)
    {
        hide();
        return;
    }

    POINT origin{client.left, client.top};
    ClientToScreen(targetWindow, &origin);
    width_ = client.right - client.left;
    height_ = client.bottom - client.top;
    SetWindowPos(window_, HWND_TOPMOST, origin.x, origin.y, width_, height_,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);

    boxes_.clear();
    for (const auto& bot : state->bots.states)
    {
        if (!bot.alive)
        {
            continue;
        }
        const auto box = projectBot(bot, state->player, width_, height_);
        if (box)
        {
            boxes_.push_back(*box);
        }
    }
    showSnaplines_ = showSnaplines;
    InvalidateRect(window_, nullptr, FALSE);
    UpdateWindow(window_);
}

void EspOverlay::hide()
{
    boxes_.clear();
    if (window_)
    {
        ShowWindow(window_, SW_HIDE);
    }
}

LRESULT CALLBACK EspOverlay::windowProcedure(HWND window, UINT message, WPARAM wParam,
                                            LPARAM lParam)
{
    EspOverlay* overlay =
        reinterpret_cast<EspOverlay*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE)
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTA*>(lParam);
        overlay = static_cast<EspOverlay*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(overlay));
    }
    if (message == WM_PAINT && overlay)
    {
        PAINTSTRUCT paint{};
        const HDC deviceContext = BeginPaint(window, &paint);
        overlay->draw(deviceContext);
        EndPaint(window, &paint);
        return 0;
    }
    if (message == WM_ERASEBKGND)
    {
        return 1;
    }
    return DefWindowProcA(window, message, wParam, lParam);
}

void EspOverlay::draw(HDC deviceContext) const
{
    RECT client{};
    GetClientRect(window_, &client);
    const HBRUSH background = CreateSolidBrush(transparentColor);
    FillRect(deviceContext, &client, background);
    DeleteObject(background);

    const HPEN boxPen = CreatePen(PS_SOLID, 2, RGB(255, 80, 80));
    const HGDIOBJ previousPen = SelectObject(deviceContext, boxPen);
    const HGDIOBJ previousBrush = SelectObject(deviceContext, GetStockObject(NULL_BRUSH));
    for (const auto& box : boxes_)
    {
        Rectangle(deviceContext, box.left, box.top, box.right, box.bottom);
        if (showSnaplines_)
        {
            MoveToEx(deviceContext, width_ / 2, height_, nullptr);
            LineTo(deviceContext, (box.left + box.right) / 2, box.bottom);
        }
    }
    SelectObject(deviceContext, previousBrush);
    SelectObject(deviceContext, previousPen);
    DeleteObject(boxPen);
}

} // namespace Arena::Cheat
