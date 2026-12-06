# ArenaLab

ArenaLab is a Phase 1 educational FPS and a foundation for future anti-cheat research. It runs a local arena with two stationary bots and two patrol bots. Patrol routes are fixed, and bots damage the player within range and line of sight. Walls and obstacles block movement and shots. Bots are hitscan targets and can be walked through. The player and bots respawn after three seconds.

## Build and run

Use CMake 3.24 or later, Git, and a C/C++ compiler with C++20 support. CMake FetchContent downloads raylib 5.5 during the first client configure. Linux needs an X11 display with OpenGL support to run the game. On Debian or Ubuntu, install the build prerequisites with:

```sh
sudo apt-get install build-essential cmake git libgl1-mesa-dev libx11-dev \
  libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

### Build everything or select components

After installing the prerequisites for your platform, run this from the repository root
on Linux or in Windows PowerShell:

```sh
cmake -P build-all.cmake
```

The script builds and tests the live-test Debug game in `build/live-game`,
ArenaTest and the standalone lab in `build/security-lab`, and the normal Release
game in `build/release`. It stops at the first failed configure, build, or test.
Set `CMAKE_BUILD_PARALLEL_LEVEL` to limit build jobs if needed.

Pass component names after `--` to build only what you need. For example:

```sh
cmake -P build-all.cmake -- arena-test
cmake -P build-all.cmake -- live-game release
cmake -P build-all.cmake -- --help
```

| Component | What it builds and tests |
| --- | --- |
| `live-game` | Debug game with live testing enabled and gameplay tests |
| `release` | Release game and gameplay tests |
| `arena-test` | ArenaTest only |
| `standalone-lab` | Standalone simulation lab and both lab tests |
| `security-lab` | ArenaTest, standalone simulation lab, and both lab tests |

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

## Standalone development security lab

`ArenaLabSecurityLab` runs a script against its own copy of the ArenaLab simulation.
Build it from the separate `dev/` CMake project. The game build has no lab target,
scenario hotkeys, or overlay. The lab has no graphics dependency and does not connect
to a running game.

```sh
cmake -S dev -B build/security-lab -DCMAKE_BUILD_TYPE=Debug
cmake --build build/security-lab --config Debug --parallel
ctest --test-dir build/security-lab -C Debug --output-on-failure
./build/security-lab/ArenaLabSecurityLab --infinite-health --infinite-ammo
```

With Visual Studio, run `build/security-lab/Debug/ArenaLabSecurityLab.exe` after building.
Both scenarios start off each invocation. Pass either flag independently, or omit both for
a baseline run. Infinite health restores a living player to full health. Infinite ammunition
refills the magazine and clears any reload timer while preserving normal firing logic.
The console displays the active scenarios and final state. Each overwrite logs the field,
original and modified values, and a Unix timestamp in milliseconds to standard error.

## Test the running game with ArenaTest

Use a separate Debug game build for live testing. The CMake option defaults to
off, and Release excludes the endpoint even if the option is enabled.
`ArenaTest` owns both scenarios. The game accepts individual bounded state
updates on IPv4 loopback and logs actual changes with their original values,
new values, and timestamps. Connecting only reads state until you turn on a
scenario. This interface is for local development sessions.

Build both executables from the repository root:

```sh
cmake -S . -B build/live-game -DCMAKE_BUILD_TYPE=Debug -DARENALAB_LIVE_TEST=ON
cmake --build build/live-game --config Debug --parallel
cmake -S dev -B build/security-lab -DCMAKE_BUILD_TYPE=Debug
cmake --build build/security-lab --config Debug --parallel
ctest --test-dir build/live-game -C Debug --output-on-failure
ctest --test-dir build/security-lab -C Debug --output-on-failure
```

In a graphical session, start the game in one terminal and the test tool in
another terminal on the same machine:

```sh
./build/live-game/ArenaLab --test-port 43851
```

```sh
./build/security-lab/ArenaTest --port 43851
```

With Visual Studio, use
`build/live-game/Debug/ArenaLab.exe --test-port 43851` and
`build/security-lab/Debug/ArenaTest.exe --port 43851`. Use the same port in
both commands. Starting the Debug game without `--test-port` leaves its
endpoint disabled.

Wait for `Connected to ArenaLab`, then type commands in the ArenaTest
terminal while the game remains open:

| Command | Effect |
| --- | --- |
| `health on` / `health off` | Start or stop restoring the living player's health. |
| `ammo on` / `ammo off` | Start or stop refilling the magazine and clearing reload timers. |
| `status` | Read the toggle states and the game's health and ammo. |
| `quit` | Exit ArenaTest and stop sending writes. |

To see the effect, enable either scenario and return to the game. Stand in
range of a bot to test health or hold fire to test ammo. The tool reapplies
values about every 25 ms, so you may see a brief drop before they recover.
Disable each scenario and verify that damage or ammunition consumption
persists. An already-dead player completes the normal respawn countdown.
