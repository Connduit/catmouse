# ArenaLab

ArenaLab is a Phase 1 educational FPS and a foundation for future anti-cheat research. It runs a local arena with two stationary bots and two patrol bots. Patrol routes are fixed, and bots damage the player within range and line of sight. Walls and obstacles block movement and shots. Bots are hitscan targets and can be walked through. The player and bots respawn after three seconds.

## Build and run

Use CMake 3.24 or later, Git, and a C/C++ compiler with C++20 support. CMake FetchContent downloads raylib 5.5 during the first client configure. Linux needs an X11 display with OpenGL support to run the game. On Debian or Ubuntu, install the build prerequisites with:

```sh
sudo apt-get install build-essential cmake git libgl1-mesa-dev libx11-dev \
  libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

### Linux

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel
ctest --test-dir build/debug --output-on-failure
./build/debug/ArenaLab
```

For Release, substitute `build/release` and `-DCMAKE_BUILD_TYPE=Release`.

### Windows

Install Visual Studio 2022 with the **Desktop development with C++** workload and a Windows SDK. From PowerShell with Git and CMake on PATH:

```powershell
cmake -S . -B build/vs -G "Visual Studio 17 2022" -A x64
cmake --build build/vs --config Debug --parallel
ctest --test-dir build/vs -C Debug --output-on-failure
.\build\vs\Debug\ArenaLab.exe
```

For Release, use `Release` for the configuration and executable directory.

### Headless simulation tests

The simulation can be configured, built, and tested without fetching raylib or installing graphics dependencies:

```sh
cmake -S . -B build/headless -DARENALAB_BUILD_GAME=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build/headless --config Debug --parallel
ctest --test-dir build/headless -C Debug --output-on-failure
```

## Controls

| Input | Action |
| --- | --- |
| Mouse | Aim |
| W / A / S / D | Move |
| Shift | Sprint |
| Space | Jump |
| Left mouse button | Fire, or hold for repeated shots |
| R | Reload |
| Esc | Quit |

The HUD shows health, magazine rounds, and reserve rounds. Holding fire with an empty magazine starts a reload if reserve rounds are available. The crosshair flashes green on a hit. The debug display shows render FPS, player position and velocity, view angles in degrees, and live/total actor count (player and bots).

## Implementation

- `simulation.*` owns arena geometry, actors, weapon state, and hit resolution. The library advances at a fixed 120 Hz and takes a plain `Command` per tick.
- `player.*` handles aim, movement, gravity, and axis-separated collision against arena boxes.
- `weapon.*` handles shot timing, ammunition, and reloads. `entity.*` handles bot patrols, health, and respawn timers.
- `input.*` buffers raylib input between simulation ticks. `render.*` reads simulation state to draw the arena, camera view, and HUD. `main.cpp` drives both loops.

The `arena_sim` library depends only on the C++ standard library and can be driven by a different process later. Phase 1 has no networking, anti-cheat detection, or external tooling.

## Development security harness

The optional harness provides two controlled scenarios for the local simulation. Both start
off each session. In an opted-in Debug client, press **F6** to toggle infinite health
and **F7** to toggle infinite ammunition. The overlay shows each setting independently.

- Infinite health restores a living player to full health around each simulation tick.
  A player already waiting to respawn finishes the normal countdown.
- Infinite ammunition refills the magazine and clears any reload timer around each tick.
  Shots still use normal timing, aiming, hit detection, and damage.
- Disabling a scenario stops its writes immediately. The next tick starts from the current
  values. Actual overwrites are logged to standard error with a Unix timestamp in
  milliseconds, the field name, and its original and modified values.

To build and test the client with the harness on Linux:

```sh
cmake -S . -B build/security -DCMAKE_BUILD_TYPE=Debug -DARENALAB_SECURITY_HARNESS=ON
cmake --build build/security --parallel
ctest --test-dir build/security -C Debug --output-on-failure
./build/security/ArenaLab
```

On Windows with Visual Studio, configure with `-DARENALAB_SECURITY_HARNESS=ON` and
build and test the `Debug` configuration. Add `-DARENALAB_BUILD_GAME=OFF` for
headless testing on either platform. The option defaults to off. Only the Debug
configuration can compile the harness, overlay, or test interfaces.
