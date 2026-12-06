// Windows backend: a WH_MOUSE_LL hook counts events carrying LLMHF_INJECTED,
// i.e. input sent by software through SendInput rather than by a device driver.
#include "anticheat/input_monitor.h"

#include <atomic>
#include <thread>
#include <windows.h>

#ifndef LLMHF_LOWER_IL_INJECTED
#define LLMHF_LOWER_IL_INJECTED 0x00000002
#endif

namespace {
std::atomic<int> g_clicks{0}, g_moves{0};
std::atomic<DWORD> g_threadId{0};
std::atomic<bool> g_ready{false};

LRESULT CALLBACK mouseProc(int n, WPARAM wp, LPARAM lp) {
    if (n >= 0) {
        auto* info = reinterpret_cast<MSLLHOOKSTRUCT*>(lp);
        if (info->flags & (LLMHF_INJECTED | LLMHF_LOWER_IL_INJECTED)) {
            if (wp == WM_LBUTTONDOWN) ++g_clicks;
            else if (wp == WM_MOUSEMOVE) ++g_moves;
        }
    }
    return CallNextHookEx(nullptr, n, wp, lp);
}

void hookMain() {
    MSG msg;
    PeekMessage(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE);  // create this thread's message queue
    g_threadId = GetCurrentThreadId();
    HHOOK hook = SetWindowsHookExW(WH_MOUSE_LL, mouseProc, GetModuleHandleW(nullptr), 0);
    g_ready = true;
    if (!hook) return;
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {}  // the hook only fires while this loop runs
    UnhookWindowsHookEx(hook);
}

class Win32Monitor : public InputMonitor {
public:
    ~Win32Monitor() override { stop(); }
    void start() override {
        stop();
        g_clicks = 0;
        g_moves = 0;
        g_ready = false;
        thread_ = std::thread(hookMain);
        while (!g_ready) std::this_thread::yield();
    }
    void stop() override {
        if (thread_.joinable()) {
            PostThreadMessage(g_threadId, WM_QUIT, 0, 0);
            thread_.join();
        }
    }
    bool supported() const override { return true; }
    int injectedClicks() const override { return g_clicks; }
    int injectedMoves() const override { return g_moves; }

private:
    std::thread thread_;
};
}  // namespace

std::unique_ptr<InputMonitor> makeInputMonitor() { return std::make_unique<Win32Monitor>(); }
