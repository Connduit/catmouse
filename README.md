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

The script builds the Debug game in `build/debug`, the ArenaCheat GUI and standalone lab in
`build/security-lab`, and the Release game in `build/release`. It stops at the first configure or build failure. Run tests separately using the commands below.
Set `CMAKE_BUILD_PARALLEL_LEVEL` to limit build jobs if needed.

Pass component names after `--` to build only what you need. For example:

```sh
cmake -P build-all.cmake -- security-lab
cmake -P build-all.cmake -- debug release
cmake -P build-all.cmake -- --help
```

| Component | What it builds |
| --- | --- |
| `debug` | Debug game |
| `release` | Release game |
| `arena-cheat` | ArenaCheat GUI only |
| `standalone-lab` | Headless simulation lab only |
| `security-lab` | ArenaCheat GUI and standalone simulation lab |

### Linux

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build/debug --parallel
ctest --test-dir build/debug --output-on-failure
./build/debug/ArenaLab
```

For Release, substitute `build/release` and `-DCMAKE_BUILD_TYPE=Release`.

### Windows

Install Visual Studio 2022 with the **Desktop development with C++** workload and a Windows SDK. From PowerShell with Git and CMake on PATH:

```powershell
cmake -S . -B build/vs -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build/vs --config Debug --parallel
ctest --test-dir build/vs -C Debug --output-on-failure
.\build\vs\Debug\ArenaLab.exe
```

For Release, use `Release` for the configuration and executable directory.

### Headless simulation tests

The simulation can be configured, built, and tested without fetching raylib or installing graphics dependencies:

```sh
cmake -S . -B build/headless -DARENALAB_BUILD_GAME=OFF -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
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
cmake -S dev -B build/security-lab -DCMAKE_BUILD_TYPE=Debug -DARENALAB_BUILD_ARENACHEAT=OFF -DBUILD_TESTING=ON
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

## ArenaCheat GUI

Run `cmake -P build-all.cmake -- debug arena-cheat` to build the game and GUI.
Open `build/security-lab/ArenaCheat` on Linux or
`build/security-lab/Debug/ArenaCheat.exe` with Visual Studio.

- **Simulation:** Click **Start simulation**, then toggle **Infinite health** and
  **Infinite ammunition** independently. The built-in scenario takes fire and
  shoots continuously. The values shown are from ArenaCheat's own simulation.
  Stopping the session resets both toggles.
- **Live game:** Reports whether the ArenaLab executable is running and shows its PID.
  Detection recognizes ArenaLab built under the standard sibling `build/debug` and
  `build/release` directories or located next to ArenaCheat. Close the game to see
  detection clear. This check uses operating-system process metadata only.
- **Live testing:** Both live controls are unavailable. ArenaLab has no supported
  live state control interface, and the monitor has no access to game state or
  process memory. Simulation results apply only to the isolated simulation.

ArenaCheat appends detection transitions and simulation changes to `ArenaCheat.log`
beside the executable when the directory is writable. A process detection result
confirms executable identity and presence, with no implication that a gameplay
experiment ran. On Linux, detection requires readable executable links in `/proc`.
On Windows, the process must permit a limited executable-path query.

## Gameplay baseline verification

The game builds in `build/debug` and `build/release` contain no live-test
endpoint. Use those directories for the current builds. An executable left in
an older `build/live-game` directory predates the removal.

For a manual gameplay check, build with `cmake -P build-all.cmake -- debug release`
and launch each ArenaLab executable. Walk forward into bot range, stop, and hold
fire for about a second. The HUD should show health falling when a bot hits and
magazine rounds falling when the player fires. With Visual Studio, the
executables are `build/debug/Debug/ArenaLab.exe` and
`build/release/Release/ArenaLab.exe`.

| Check | Observed result |
| --- | --- |
| Linux Debug and Release gameplay | Both launched under Xvfb, accepted movement and firing, showed 52 health and 8 magazine rounds with 60 in reserve, and exited cleanly. |
| Automated Linux gameplay regressions | Passed in Debug and Release. |
| Standalone infinite health and ammunition regressions | Both scenarios passed in the isolated simulation. |
| Live external memory modification | Unverified for both scenarios and build configurations. |
| Native Windows gameplay | Unverified. |
