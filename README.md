# Aim Trainer + Anti-Cheat (cat-and-mouse)

A tiny aim-trainer game and a deliberately simple anti-cheat, built to learn how
anti-cheat works by alternating rounds: write a cheat, then improve the detection, repeat.
Only run cheats against this game on your own machine.

## Layout
```
src/anticheat/   anti-cheat library (no SDL dependency)
  anticheat.*              reaction-time check + report/log
  input_monitor.h          platform interface: "was this input injected?"
  input_monitor_win32.cpp  Windows backend (WH_MOUSE_LL hook, LLMHF_INJECTED)
  input_monitor_stub.cpp   Linux/macOS placeholder (backend not written yet)
src/game/        SDL2 aim trainer (calls only onSpawn / onClick / report)
tests/           dependency-free tests for the anti-cheat logic
```

## Build
Requires CMake 3.16+, a C++17 compiler, and SDL2 for the game.

**Linux**
```
sudo apt install build-essential cmake libsdl2-dev     # Debian/Ubuntu
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/aimtrainer
```

**Windows** (Visual Studio 2019+ or MinGW; SDL2 is downloaded automatically)
```
cmake -S . -B build -DAIMTRAINER_FETCH_SDL=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
build\Release\aimtrainer.exe
```
(Use `-DAIMTRAINER_FETCH_SDL=ON` on Linux too if you have no system SDL2. Use
`-DAIMTRAINER_BUILD_GAME=OFF` to build only the anti-cheat library and tests.)

## Anti-cheat v1
1. **Injected input** (Windows only): software-sent mouse events are counted.
2. **Reaction floor**: a hit under 120 ms after a target appears is flagged.

Results show at the end of each round and are appended to `anticheat_log.txt`.

## Rounds
- [x] Round 1: game + basic anti-cheat
- [ ] Round 2: cheat A, a screen-reading auto-clicker using injected input
- [ ] Round 3: anti-cheat catches it, cheat B evades v1
- [ ] Later: behavioral analysis (timing/mouse-path statistics), integrity checks, server-side scoring, Linux backend (X11 XInput2 / evdev)
