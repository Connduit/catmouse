# ArenaGame

ArenaGame is a Phase 1 educational FPS and a foundation for future anti-cheat research. It runs a local arena with two stationary bots and two patrol bots. Patrol routes are fixed, and bots damage the player within range and line of sight. Walls and obstacles block movement and shots. Bots are hitscan targets and can be walked through. The player and bots respawn after three seconds.

## Build and run

Install CMake 3.24 or later, Git, and Visual Studio 2022 with **Desktop development with C++** and a Windows SDK. CMake FetchContent downloads raylib 5.5 during the first client configure.

### Debug and Release presets

From the repository root:

```powershell
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug

cmake --preset release
cmake --build --preset release --parallel
ctest --preset release
```

Add `-G "Visual Studio 17 2022" -A x64` to the first configure
of each preset if needed. Both presets build ArenaGame, ArenaCheat, and ArenaAntiCheat.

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

```powershell
cmake --build --preset debug --target clean
cmake --build --preset release --target clean
```

This keeps the CMake cache and downloaded dependencies. To reset a configuration's
cache, use `cmake --preset debug --fresh` or `cmake --preset release --fresh`, then
build and test again.

### Individual components

To build only a target from a configured Debug preset:

```powershell
cmake --build --preset debug --target ArenaGame
cmake --build --preset debug --target ArenaCheat
```

For build-only runs, use the existing helper from the repository root:

```powershell
cmake -P build-all.cmake
cmake -P build-all.cmake -- debug arena-cheat
cmake -P build-all.cmake -- --help
```

| Component | Output tree | Builds |
| --- | --- | --- |
| `debug` | `build/Debug` | ArenaGame, ArenaCheat, and ArenaAntiCheat |
| `release` | `build/Release` | ArenaGame, ArenaCheat, and ArenaAntiCheat |
| `arena-cheat` | `build/Debug` | ArenaCheat GUI |
| `security-lab` | `build/Debug` | Alias for `arena-cheat` |

The helper does not build or run tests. Set `CMAKE_BUILD_PARALLEL_LEVEL` to limit its
parallel jobs. The root configure options `ARENAGAME_BUILD_GAME`,
`ARENAGAME_BUILD_SECURITY_LAB`, and `ARENAGAME_BUILD_ARENACHEAT` also allow
component-only build trees.

### Headless simulation tests

```powershell
cmake -S . -B build/headless -DCMAKE_BUILD_TYPE=Debug -DARENAGAME_BUILD_GAME=OFF -DARENAGAME_BUILD_SECURITY_LAB=OFF -DARENAGAME_BUILD_ANTICHEAT=OFF -DBUILD_TESTING=ON
cmake --build build/headless --config Debug --parallel
ctest --test-dir build/headless -C Debug --output-on-failure
```

## Run after building

Launch from the repository root using the paths for your build.

| Application | Windows PowerShell |
| --- | --- |
| Debug ArenaGame | `.\build\Debug\bin\ArenaGame.exe` |
| Debug ArenaCheat | `.\build\Debug\bin\ArenaCheat.exe` |
| Release ArenaGame | `.\build\Release\bin\ArenaGame.exe` |
| Release ArenaCheat | `.\build\Release\bin\ArenaCheat.exe` |

ArenaGame runs on its own. Open ArenaCheat to monitor a running ArenaGame in the Live Game view.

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

- `apps/ArenaGame` owns the input, rendering, and game loop.
- `apps/ArenaCheat` owns the GUI and live-game connection.
- `libs/gameplay` owns the game rules. The game and development tools compile
  the same sources into separate targets. Private access for the memory reader
  is enabled only on the development variant.
- `libs/common` contains the geometry and vector types shared by the simulation
  and its consumers.
- `tests` contains component-specific regression suites. `assets`, `cmake`, and
  `docs` contain shared resources, build support, and documentation.

## Implementation

- `arena_world.*` owns arena geometry, actors, weapon state, and hit resolution. The library advances at a fixed 120 Hz and takes a plain `Command` per tick.
- `player.*` handles aim, movement, gravity, and axis-separated collision against arena boxes.
- `weapon.*` handles shot timing, ammunition, and reloads. `entity.*` handles bot patrols, health, and respawn timers.
- `input.*` buffers raylib input between simulation ticks. `render.*` reads simulation state to draw the arena, camera view, and HUD. `match.cpp` runs the game loop and publishes telemetry. `config.cpp` initializes the window and HUD font.

The `arena_sim` library depends only on the C++ standard library and can be driven by a different process later.

## ArenaCheat GUI

Run `cmake -P build-all.cmake -- debug arena-cheat` to build the game and GUI.
Open `build/Debug/bin/ArenaCheat.exe`.

ArenaCheat opens directly to the Live Game view. It recognizes ArenaGame under
`build/Debug`, `build/Release`, or next to ArenaCheat. When the live read
succeeds, the GUI displays the player's health, ammunition, position, and view
angles, as well as the bot count.

The infinite health and ammunition toggles require writable access. They
display `N/A` when access or a live snapshot is unavailable. Use ArenaGame and
ArenaCheat from the same build configuration and source tree. Live access
depends on OS permissions and the state layout matching between the programs.
The GUI logs detection transitions and toggle changes to `ArenaCheat.log`.
The Aimbot control toggles a placeholder for the local ArenaGame simulation.
The placeholder has no target selection or angle calculation.

ArenaCheat's entry point is in `apps/ArenaCheat/src/main.cpp`. The application
in `core` coordinates the update and rendering loop. `ApplicationWindow` owns the
window and font lifetime. `process` discovers and validates ArenaGame, and
`memory` handles process attachment and data acquisition. `Game` consumes
snapshots and tracks freshness independently of acquisition status.
`FeatureManager` runs enabled features, `Menu` draws the Live
Game view, and `SessionLog` records transitions. See [ArenaCheat resources](apps/ArenaCheat/resources/README.md)
for the shared font and its runtime location.

### Live snapshots

`Memory` keeps process addresses and handles private. Successful
reads produce a locally owned snapshot grouped into player, weapon, bot
statistics, and metadata. The steady-clock timestamp records when the reads
finished. Successful samples advance the sequence within one attachment,
starting at 1. The underlying reads happen separately while the game runs,
so fields may reflect different simulation ticks.

The menu reads the latest observation from `Game`. Feature toggles are
stored in `FeatureManager`. A failed read returns a status with
no snapshot, and a missing or replaced target clears the prior observation.
A successful observation at least one second old is stale. The GUI hides
stale and unavailable values and disables their controls.

The automated `arena_memory_reader` test reads the test process's own state.
It does not verify writes against a separate ArenaGame process.

## Gameplay baseline verification

Build with `cmake -P build-all.cmake -- debug release` and launch the game from
`build/Debug/bin` and `build/Release/bin`. Walk forward into bot range, stop, and hold fire for
about a second. The HUD should show health falling when a bot hits and magazine
rounds falling when the player fires.

| Check | Observed result |
| --- | --- |
| Live external memory modification | Unverified for both scenarios and build configurations. |
| Native Windows gameplay | Unverified. |

See the [ArenaAntiCheat guide](docs/ArenaAntiCheat.md) for detection-only monitoring and integrity checks.
