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

## Behavioral analysis

Start ArenaLab and ArenaAntiCheat as above. In ArenaAntiCheat, start monitoring
and open **Show behavioral analysis**. Its own switch controls analysis
independently of the integrity checks. The panel shows the session sample count,
statistics from the most recent completed window, the research score, and recent
behavioral events. While waiting for the first complete window, it shows
provisional statistics and an unavailable score. An incomplete or idle window
can have **Insufficient data** even with a healthy feed. **Telemetry unavailable**
means the monitor could not read a fresh feed. Counts and events remain visible
when switching back to integrity monitoring.

### Live telemetry

ArenaLab publishes a bounded, versioned `ArenaLab.<pid>.aim` snapshot about four
times a second. Each entry corresponds to a rendered frame and supplies a
monotonic game-clock timestamp, frame duration, player position and eye height,
yaw, pitch, and roll, raylib mouse deltas, bot centers and line of sight from the
player's eye, and counts of shots and hits resolved by the game during that
frame. A frame can cover several simulation ticks. Bot visibility is sampled at
the center of each living bot using the arena's collision geometry. It is an
occlusion estimate and does not account for partial exposure or the exact
rendering frustum. The current game uses one hitbox per bot and has no headshot
event, so the panel displays headshot data as unavailable.

The monitor reads the file only. It deduplicates overlapping batches by
sequence number. Missing sequences, large frame gaps, and invalid timestamps
break continuity. Death and respawn break aim derivatives and target tracking.
A game restart or an analysis toggle starts a new analysis session.

### Measurements and scoring

- **Speed and acceleration.** Compute wrapped yaw and pitch differences using
  monotonic time deltas. Scale yaw by the cosine of pitch and estimate
  acceleration from consecutive velocity vectors. Mouse deltas are retained as
  input context. Derivative peaks alone carry no score.
- **Acquisition and path.** Follow the nearest visible bot center in the
  attention cone. Measure time from an off-center observation to entering the
  lock radius. Directness is net camera displacement divided by total angular
  travel during acquisition.
- **Tracking.** Measure the fraction of eligible moving-target time with low
  angular error and low relative aim velocity while following the same target.
  Apparently stationary targets provide no tracking evidence.
- **Switching.** Count acquisitions of a different target. A fast switch also
  needs a rapid, direct acquisition shortly after alignment with the earlier
  target.
- **Accuracy.** Divide hit events by resolved shots over the same window. Mouse
  button presses during a cooldown or reload are not shots.

The default 12-second windows need at least 120 samples and enough acquisitions,
moving-target tracking time, or shots to score. Repeated fast direct
acquisitions contribute 30 points, rapid switches 20, sustained low-error
tracking 30, and high accuracy 20. A suspicious window requires at least two
contributing observations and 65 points by default. The log records the window's
metrics and contributing observations. The 0–100 score is a research heuristic
and has no probability calibration.

For research, put an optional `ArenaAntiCheat.behavior.conf` beside the monitor
executable and relaunch it. Use one whitespace-separated key and value per line.
Omitted settings retain their defaults. Invalid files are logged and fall back
to defaults. These are all supported keys and default values.

```text
windowSeconds 12
minSamples 120
maxGapSeconds 0.2
attentionDegrees 30
lockDegrees 2.5
fastSeconds 0.14
snapSpeed 450
directness 0.92
minAcquisitions 3
minSwitches 3
switchSeconds 0.5
movingDegreesPerSecond 8
trackingErrorSpeed 12
trackingSeconds 1.5
trackingRatio 0.90
minShots 12
accuracyRatio 0.90
suspiciousScore 65
```

### Limitations

The thresholds have not been validated against human players. Skilled flicks,
high sensitivity, close or predictable bots, target overlap, and irregular
frame timing can skew observations. Nearby targets can swap which center is
nearest even if the player intended to keep tracking the first target.
Game-provided telemetry is unauthenticated and can be falsified by a
compromised game. The research score never triggers enforcement.

Run the synthetic behavioral tests using
`ctest --preset debug -R arena_anticheat_behavior --output-on-failure`.

For a live baseline, keep the default settings, start monitoring, and play for
at least three windows. Move between cover, aim normally, fire at bots and into
open space, and reload. Review the `category="behavior"` entries in
`ArenaAntiCheat.log`. Count alert windows separately from below-threshold and
insufficient-data windows. An idle window with insufficient data should not be
included when estimating an alert rate over scored windows.

### Behavioral verification and overhead

At the time of behavioral verification, all six tests passed on Linux in Debug
and Release. A MinGW Debug cross-build produced ArenaLab, ArenaAntiCheat, and the behavioral test executable.
Native Windows execution remains unverified.

In Linux Xvfb runs, both configurations recorded live shots and hits from
ordinary scripted movement and firing. The toggles were exercised through the
GUI. Four windows had enough evidence to score, and none was flagged. This
small scripted baseline is not an estimate of a human-player false-positive
rate. Only the synthetic fixtures exercised high-scoring aim traces.

In paired eight-second samples with the integrity checks and software-rendered
GUI running, the Release monitor used 18.5% of one logical core with behavioral
analysis off and 19.5% with it on, with about 81 MiB RSS in each sample.
Debug measurements fluctuated from 45.1% off to 42.4% on, with about 82 MiB RSS
in both samples. The Debug CPU readings are too noisy to isolate an effect.
ArenaLab collected telemetry in both conditions. Observed snapshots used about
86–111 KiB on disk, and the comparison does not isolate game-side CPU overhead.
