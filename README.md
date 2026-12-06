# ArenaLab

ArenaLab is a Phase 1 educational FPS and a foundation for future anti-cheat research. It runs a local arena with two stationary bots and two patrol bots. Patrol routes are fixed, and bots damage the player within range and line of sight. Walls and obstacles block movement and shots. Bots are hitscan targets and can be walked through. The player and bots respawn after three seconds.

## Build and run

Use CMake 3.24 or later, Git, and a C/C++ compiler with C++20 support. CMake FetchContent downloads raylib 5.5 during the first client configure. Linux needs an X11 display with OpenGL support to run the game. On Debian or Ubuntu, install the build prerequisites with:

```sh
sudo apt-get install build-essential cmake git libgl1-mesa-dev libx11-dev \
  libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

### Debug and Release presets

From the repository root:

```sh
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug

cmake --preset release
cmake --build --preset release --parallel
ctest --preset release
```

On Windows, install Visual Studio 2022 with **Desktop development with C++**
and a Windows SDK. Add `-G "Visual Studio 17 2022" -A x64` to the first configure
of each preset if needed. Both presets build ArenaLab, ArenaCheat, and the standalone lab.

The build helper and presets use the same layout, with `Debug` or `Release`
as the configuration directory:

```text
build/
└── Debug/ or Release/
    ├── bin/           # applications, Windows runtime DLLs, and linker PDBs
    │   └── assets/     # bundled font and license
    ├── lib/           # static and import libraries
    ├── tests/         # test executables when BUILD_TESTING is enabled
    └── intermediate/ # CMake cache, projects, objects, and fetched dependencies
```

### Clean or reconfigure

Remove a configuration's compiled outputs with CMake's clean target:

```sh
cmake --build --preset debug --target clean
cmake --build --preset release --target clean
```

This keeps the CMake cache and downloaded dependencies. To reset a configuration's
cache, use `cmake --preset debug --fresh` or `cmake --preset release --fresh`, then
build and test again.

### Individual components

To build only a target from a configured Debug preset:

```sh
cmake --build --preset debug --target ArenaLab
cmake --build --preset debug --target ArenaCheat
```

For build-only runs, use the existing helper from the repository root:

```sh
cmake -P build-all.cmake
cmake -P build-all.cmake -- debug arena-cheat
cmake -P build-all.cmake -- --help
```

| Component | Output tree | Builds |
| --- | --- | --- |
| `debug` | `build/Debug` | ArenaLab, ArenaCheat, and standalone lab |
| `release` | `build/Release` | ArenaLab, ArenaCheat, and standalone lab |
| `arena-cheat` | `build/Debug` | ArenaCheat GUI |
| `standalone-lab` | `build/Debug` | Headless simulation lab |
| `security-lab` | `build/Debug` | ArenaCheat GUI and standalone lab |

The helper does not build or run tests. Set `CMAKE_BUILD_PARALLEL_LEVEL` to limit its
parallel jobs. The root configure options `ARENALAB_BUILD_GAME`,
`ARENALAB_BUILD_SECURITY_LAB`, and `ARENALAB_BUILD_ARENACHEAT` also allow
component-only build trees.

### Headless simulation tests

```sh
cmake -S . -B build/headless -DCMAKE_BUILD_TYPE=Debug -DARENALAB_BUILD_GAME=OFF -DARENALAB_BUILD_SECURITY_LAB=OFF -DBUILD_TESTING=ON
cmake --build build/headless --config Debug --parallel
ctest --test-dir build/headless -C Debug --output-on-failure
```

## Run after building

Launch from the repository root using the paths for your build.

| Application | Linux | Windows PowerShell |
| --- | --- | --- |
| Debug ArenaLab | `./build/Debug/bin/ArenaLab` | `.\build\Debug\bin\ArenaLab.exe` |
| Debug ArenaCheat | `./build/Debug/bin/ArenaCheat` | `.\build\Debug\bin\ArenaCheat.exe` |
| Release ArenaLab | `./build/Release/bin/ArenaLab` | `.\build\Release\bin\ArenaLab.exe` |
| Release ArenaCheat | `./build/Release/bin/ArenaCheat` | `.\build\Release\bin\ArenaCheat.exe` |

ArenaLab runs on its own. In ArenaCheat, choose **Simulation** to try the
isolated scenarios or **Live game** to read live state from a running ArenaLab.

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

## Repository layout

- `apps/ArenaLab` owns the input, rendering, and game loop.
- `apps/ArenaCheat` owns the GUI, process monitor, standalone lab, and cross-process memory reader.
- `libs/simulation` owns the game rules and the live-state anchor. The game and development tools compile
  the same sources into separate targets. The harness and memory reader access is enabled only on
  the development variant.
- `libs/common` contains the geometry and vector types shared by the simulation
  and its consumers.
- `tests` contains component-specific regression suites. `assets`, `cmake`, and `docs` contain shared resources, build support, and documentation.

## Implementation

- `simulation.*` owns arena geometry, actors, weapon state, and hit resolution. The library advances at a fixed 120 Hz and takes a plain `Command` per tick.
- `player.*` handles aim, movement, gravity, and axis-separated collision against arena boxes.
- `weapon.*` handles shot timing, ammunition, and reloads. `entity.*` handles bot patrols, health, and respawn timers.
- `input.*` buffers raylib input between simulation ticks. `render.*` reads simulation state to draw the arena, camera view, and HUD. `main.cpp` drives both loops.
- `introspect.hpp` defines the live-state anchor ArenaLab publishes at startup. The anchor holds a magic signature, a version field, and the in-process address of the live `Simulation`.

The `arena_sim` library depends only on the C++ standard library and can be driven by a different process later. Phase 1 has no networking, anti-cheat detection, or external tooling beyond the read-only memory introspection described below.

## Standalone development security lab

`ArenaLabSecurityLab` runs a script against its own copy of the ArenaLab simulation.
Its implementation lives in `apps/ArenaCheat`. The console lab has no graphics
dependency. It uses an isolated simulation, and it can be built without the game or GUI.

```sh
cmake -P build-all.cmake -- standalone-lab
./build/Debug/bin/ArenaLabSecurityLab --infinite-health --infinite-ammo
```

With Visual Studio, use `build/Debug/bin/ArenaLabSecurityLab.exe`.
Both scenarios start off each invocation. Pass either flag independently, or omit both for
a baseline run. Infinite health restores a living player to full health. Infinite ammunition
refills the magazine and clears any reload timer while preserving normal firing logic.
The console displays the active scenarios and final state. Each overwrite logs the field,
original and modified values, and a Unix timestamp in milliseconds to standard error.

## ArenaCheat GUI

Run `cmake -P build-all.cmake -- debug arena-cheat` to build the game and GUI.
Open `build/Debug/bin/ArenaCheat` on Linux or
`build/Debug/bin/ArenaCheat.exe` with Visual Studio.

- **Simulation:** Click **Start simulation**, then toggle **Infinite health** and
  **Infinite ammunition** independently. The built-in scenario takes fire and
  shoots continuously. The values shown are from ArenaCheat's own simulation.
  Stopping the session resets both toggles.
- **Live game:** Reports whether the ArenaLab executable is running, shows its PID,
  and reads live state from ArenaLab's process memory. Detection recognizes
  ArenaLab built under the standard `build/Debug` and `build/Release` output
  trees or located next to ArenaCheat. When the live memory read succeeds, the
  panels show the player's current health, ammunition, position, view angles,
  alive bot count, and hit indicator. Close the game to see detection clear.
  See [Memory introspection](#memory-introspection) for details and limitations.
- **Live testing:** Live write controls remain unavailable. ArenaLab has no
  supported live state control interface, so the **Infinite health** and
  **Infinite ammunition** toggles read as `N/A` in live mode. Live memory reads
  are read-only; ArenaCheat never writes to ArenaLab's process memory.

ArenaCheat appends detection transitions, simulation changes, and memory read
status transitions to `ArenaCheat.log` beside the executable when the directory
is writable. A process detection result confirms executable identity and
presence, with no implication that a gameplay experiment ran. On Linux,
detection requires readable executable links in `/proc`. On Windows, the
process must permit a limited executable-path query.

## Memory introspection

ArenaLab publishes an `ArenaLabStateAnchor` global at startup. The anchor
contains a 16-byte magic signature, a version field, and the in-process address
of the live `Simulation` object. ArenaCheat scans the ArenaLab executable module
for the magic, reads the anchor, then reads the `Simulation` fields by offset.
Field offsets are computed locally from the same `arena_sim` / `arena_lab_sim`
sources ArenaLab links, so the layouts match across the two binaries by
construction.

The read is **read-only**. ArenaCheat does not write to ArenaLab's process
memory. Live write controls (`Infinite health`, `Infinite ammunition`) remain
unavailable in live mode.

Limitations:

- Both binaries must be built from the same source tree and compiled with the
  same compiler, standard, and architecture, or the offset layout may diverge.
  ArenaCheat does not currently detect layout mismatches.
- Cross-process reads require operating-system permission. On Linux, ArenaCheat
  must be allowed to read `/proc/<pid>/mem` (same user, `CAP_SYS_PTRACE`, or
  `kernel.yama.ptrace_scope` ≤ 1). On Windows, ArenaCheat must be able to open
  ArenaLab with `PROCESS_VM_READ` (same user, or administrator).
- ArenaCheat reports read failures as `Memory read failed`, `Live anchor not
  found`, or `Simulation not yet published` so the GUI can distinguish them
  from a clean process exit.

## Gameplay baseline verification

Build with `cmake -P build-all.cmake -- debug release` and launch the game from
`build/Debug/bin` and `build/Release/bin`. Walk forward into bot range, stop, and hold fire for
about a second. The HUD should show health falling when a bot hits and magazine
rounds falling when the player fires.

| Check | Observed result |
| --- | --- |
| Linux Debug and Release gameplay | Both launched under Xvfb, accepted movement and firing, showed 52 health and 8 magazine rounds with 60 in reserve, and exited cleanly. |
| Automated Linux gameplay regressions | Passed in Debug and Release. |
| Standalone infinite health and ammunition regressions | Both scenarios passed in the isolated simulation. |
| Live external memory read | Verified via self-process introspection test in Debug. Reads the anchor and `Simulation` fields by offset without writing. |
| Live external memory modification | Unverified for both scenarios and build configurations. |
| Native Windows gameplay | Unverified. |
