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
of each preset if needed. Both presets build ArenaLab, ArenaCheat, and ArenaAntiCheat.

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
| `debug` | `build/Debug` | ArenaLab, ArenaCheat, and ArenaAntiCheat |
| `release` | `build/Release` | ArenaLab, ArenaCheat, and ArenaAntiCheat |
| `arena-cheat` | `build/Debug` | ArenaCheat GUI |
| `security-lab` | `build/Debug` | Alias for `arena-cheat` |

The helper does not build or run tests. Set `CMAKE_BUILD_PARALLEL_LEVEL` to limit its
parallel jobs. The root configure options `ARENALAB_BUILD_GAME`,
`ARENALAB_BUILD_SECURITY_LAB`, and `ARENALAB_BUILD_ARENACHEAT` also allow
component-only build trees.

### Headless simulation tests

```sh
cmake -S . -B build/headless -DCMAKE_BUILD_TYPE=Debug -DARENALAB_BUILD_GAME=OFF -DARENALAB_BUILD_SECURITY_LAB=OFF -DARENALAB_BUILD_ANTICHEAT=OFF -DBUILD_TESTING=ON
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

ArenaLab runs on its own. Open ArenaCheat to monitor a running ArenaLab in the Live Game view.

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
- `apps/ArenaCheat` owns the GUI and live-game connection.
- `libs/simulation` owns the game rules. The game and development tools compile
  the same sources into separate targets. Private access for the memory reader
  is enabled only on the development variant.
- `libs/common` contains the geometry and vector types shared by the simulation
  and its consumers.
- `tests` contains component-specific regression suites. `assets`, `cmake`, and
  `docs` contain shared resources, build support, and documentation.

## Implementation

- `simulation.*` owns arena geometry, actors, weapon state, and hit resolution. The library advances at a fixed 120 Hz and takes a plain `Command` per tick.
- `player.*` handles aim, movement, gravity, and axis-separated collision against arena boxes.
- `weapon.*` handles shot timing, ammunition, and reloads. `entity.*` handles bot patrols, health, and respawn timers.
- `input.*` buffers raylib input between simulation ticks. `render.*` reads simulation state to draw the arena, camera view, and HUD. `main.cpp` drives both loops.

The `arena_sim` library depends only on the C++ standard library and can be driven by a different process later.

## ArenaCheat GUI

Run `cmake -P build-all.cmake -- debug arena-cheat` to build the game and GUI.
Open `build/Debug/bin/ArenaCheat` on Linux or
`build/Debug/bin/ArenaCheat.exe` with Visual Studio.

ArenaCheat opens directly to the Live Game view. It recognizes ArenaLab under
`build/Debug`, `build/Release`, or next to ArenaCheat. When the live read
succeeds, the GUI displays the player's health, ammunition, position, and view
angles, as well as the bot count.

The infinite health and ammunition toggles require writable access. They
display `N/A` when access or a live snapshot is unavailable. Use ArenaLab and
ArenaCheat from the same build configuration and source tree. Live access
depends on OS permissions and the state layout matching between the programs.
The GUI logs detection transitions and toggle changes to `ArenaCheat.log`.
The Aimbot control is a disabled placeholder. Its display does not indicate
that an aim experiment ran.

ArenaCheat's entry point is in `apps/ArenaCheat/src/main.cpp`. The `core` module
owns the window and font lifetime, `gui` draws the Live Game view, and `target`
finds the ArenaLab executable. The session in `features` coordinates the
existing health and ammunition controls with `backend/memory`, while
`diagnostics` records transitions. See [ArenaCheat resources](apps/ArenaCheat/resources/README.md)
for the shared font and its runtime location.

### Live snapshots

`ArenaLabMemoryReader` keeps process addresses and handles private. Successful
reads produce a locally owned snapshot grouped into player, weapon, bot
statistics, and metadata. The steady-clock timestamp records when the reads
finished. Successful samples advance the sequence within one attachment,
starting at 1. The underlying reads happen separately while the game runs,
so fields may reflect different simulation ticks.

`LiveGameSession` selects the target and passes each read result to the menu.
Feature toggles remain session settings. A failed read returns a status with
no snapshot, and a missing or replaced target clears the prior observation.
A successful observation at least one second old is stale. The GUI hides
stale and unavailable values and disables their controls.

The automated `arena_memory_reader` test reads the test process's own state.
It does not verify writes against a separate ArenaLab process.

## Gameplay baseline verification

Build with `cmake -P build-all.cmake -- debug release` and launch the game from
`build/Debug/bin` and `build/Release/bin`. Walk forward into bot range, stop, and hold fire for
about a second. The HUD should show health falling when a bot hits and magazine
rounds falling when the player fires.

| Check | Observed result |
| --- | --- |
| Linux Debug and Release gameplay | Both launched under Xvfb, accepted movement and firing, showed 52 health and 8 magazine rounds with 60 in reserve, and exited cleanly. |
| Automated Linux gameplay regressions | Passed in Debug and Release. |
| Live external memory modification | Unverified for both scenarios and build configurations. |
| Native Windows gameplay | Unverified. |

See the [ArenaAntiCheat guide](docs/ArenaAntiCheat.md) for detection-only monitoring and integrity checks.
