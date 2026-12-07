# ArenaAntiCheat v0.2

ArenaAntiCheat is a standalone, detection-only development tool. Build ArenaLab
and the monitor from the repository root.

```sh
cmake --preset debug
cmake --build --preset debug --target ArenaLab ArenaAntiCheat
```

Use the `release` preset for Release. Open both applications from
`build/Debug/bin` or `build/Release/bin`. On Windows, use the `.exe` files.
Click **Start monitoring** or press **Space**. Each check has its own On/Off
button, status, and count. Counts are for the current monitor process.
**Unavailable** means the monitor could not obtain usable evidence.

## Detection mechanisms

| Check | Evidence and behavior |
| --- | --- |
| Executable integrity | Compares the observed ArenaLab file's SHA-256 against its adjacent build-generated `ArenaLab.sha256`. Debug and Release have separate manifests. Missing, unreadable, and malformed inputs are reported separately from a mismatch. |
| Runtime integrity | Compares readable executable pages belonging to ArenaLab's main image against the first readable snapshot of that process. It reads Linux `/proc/<pid>/mem` or Windows `ReadProcessMemory` using read-only access. Comparing the same process against itself accounts for loader relocations and ASLR. Writable gameplay data and other modules are outside this check. |
| Module integrity | Inventories file-backed executable mappings from Linux `/proc/<pid>/maps` or loaded modules from Windows Tool Help. The first inventory becomes the baseline. Later loads and unloads are logged. New paths outside the startup inventory and normal OS library roots are suspicious. Late-loading drivers or overlays outside those roots can still get flagged. |
| Health integrity | Compares actual player health against its bounds and the game's ledger of legitimate damage and respawns. The current game has no separate healing mechanic. |
| Ammunition integrity | Compares actual magazine and reserve values against bounds and the ledger's shot, reload transfer, and respawn updates. |
| Anti-cheat lifecycle | ArenaLab checks the heartbeat once per second when both apps share an output directory. A heartbeat older than five seconds after monitoring was observed produces a game warning and increments a loss counter. An explicit stop is handled separately. When the monitor returns, it can report the loss if the same game is still running. |

The monitor uses the PID and executable path to track the target and samples
about once a second. A game restart creates new runtime and module baselines.
If several matching games run, the lowest PID is selected. The monitor neither
terminates processes nor enforces penalties.

`ArenaAntiCheat.log` records Unix timestamps in milliseconds, categories, and
severities. Suspicious records include the expected and observed behavior and
the reason. Continuous findings are grouped instead of logged on every poll.
The log counts are research signals. ArenaCheat presence alone produces no event.

## Trust and coverage

- ArenaLab publishes snapshots of its actual state about four times per second
  to a PID-specific file beside the executable. ArenaAntiCheat only reads that
  file. Stale, missing, and invalid telemetry is unavailable.
- The manifest, telemetry, and heartbeat are unauthenticated local files. The
  game supplies the values and ledger, so a compromised game can falsify both.
  Brief changes between samples can be missed. Gameplay checks are evidence of
  inconsistent reported state.
- An initial code or module baseline may already include changes. The runtime
  check covers at most 32 MiB of readable main-image executable pages. The
  module check identifies paths and changes in the inventory, with no signature
  verification or coverage of anonymous executable mappings. OS policy,
  permissions, or architecture may prevent reads. The monitor requests no
  privilege elevation. Debugger breakpoints and profilers that alter code can
  produce runtime findings.
- When the monitor terminates unexpectedly, it cannot write its own log. The
  live game reports the loss first. The restarted monitor can log it from
  telemetry while the game is still open. Use one monitor per output directory.

## Reproducing the checks

- **Executable mismatch.** Use a temporary copy of an output `bin` directory,
  including assets and the manifest. Launch the copied apps, start monitoring,
  and replace the copy's manifest with 64 zero digits. Expect one suspicious
  executable event. Restore the manifest to observe recovery.
- **Lifecycle interruption.** Start both apps from the same directory and
  confirm lifecycle checks pass. End ArenaAntiCheat abruptly, without pressing
  Stop. After the timeout, inspect ArenaLab's output for the heartbeat warning.
  Restart ArenaAntiCheat while ArenaLab stays open. Expect a lifecycle event.
  An ordinary Stop should produce no heartbeat-loss event.
- **Runtime, module, health, and ammunition anomalies.** Build the tests and
  run `ctest --preset debug -R arena_anticheat_runtime --output-on-failure`.
  This test changes a captured code snapshot and inventory in fixtures, checks
  health and ammo bounds and restoration against the ledger, and verifies
  module enumeration and code reads against its own running process. The same
  test also drives ordinary damage, shooting, reloading, and respawning through
  the game rules. It does not alter another process.
- **Live baseline.** Start both apps, wait for checks to pass, then move into
  bot range, fire, reload, and let the player respawn. Observe the HUD and
  confirm no gameplay alerts. Close and relaunch ArenaLab to check a new PID
  and fresh baselines.

Run the full regression suite with:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
cmake --preset release
cmake --build --preset release
ctest --preset release
```

## Verification and overhead

Linux Debug and Release each built and passed all five tests. A MinGW Debug
cross-build produced the Windows monitor, game, and runtime test executable.
Native Windows execution was not verified.

Live Linux Debug and Release runs both verified code sampling, module inventory,
health and ammo telemetry during ordinary play, a single warning for a temporary
manifest mismatch, heartbeat loss after abrupt monitor termination, and fresh
baselines after a game restart. No suspicious events occurred during ordinary
play in these runs. Code, module, and gameplay anomaly classifications were
tested with fixtures. Live code or gameplay memory tampering was not exercised.

In an eight-second Linux Xvfb sample with ArenaLab open and software rendering,
ArenaAntiCheat's CPU use and resident memory changed as follows. CPU is expressed
as a percentage of one logical core. Both columns include the monitor's GUI.

| Build | Monitoring stopped | All checks enabled |
| --- | --- | --- |
| Debug | 19.5% CPU, 79.8 MiB RSS | 42.5% CPU, 81.5 MiB RSS |
| Release | 19.5% CPU, 79.6 MiB RSS | 22.0% CPU, 80.9 MiB RSS |

These short samples show the incremental cost of monitoring in this setup.
ArenaLab publishes telemetry in both measurements, so they do not isolate the
game-side telemetry cost.
