# ArenaAntiCheat

ArenaAntiCheat is a separate, detection-only development tool. Build both apps
from the repository root:

```sh
cmake --preset debug
cmake --build --preset debug --target ArenaLab ArenaAntiCheat
```

Use the corresponding `release` preset for a Release build. To build just the
monitor, run `cmake --build --preset debug --target ArenaAntiCheat` or
`cmake -P build-all.cmake -- arena-anticheat`.

Open `build/Debug/bin/ArenaAntiCheat` and `build/Debug/bin/ArenaLab` on Linux.
On Windows, open the corresponding `.exe` files. Click **Start monitoring**
or press **Space**. Start or close ArenaLab to see the process status change.
A matching executable shows **SHA-256 matches build manifest**. Close and
restart ArenaLab to see the monitor detect the new PID.

## Detection and status

- **Process identity.** The monitor polls once per second. It checks executable
  identity using Linux `/proc` metadata or the limited Windows executable-path
  query. It recognizes ArenaLab beside the monitor and in the project’s standard
  build layouts. If several matches are running, it monitors the lowest PID.
- **Executable integrity.** Linking ArenaLab creates an `ArenaLab.sha256` manifest
  beside the executable. Debug and Release builds produce their own manifests.
  The monitor checks the detected executable’s file against the manifest beside
  that executable. A mismatch counts once on a transition into mismatch for
  the observed process. Missing manifests and unreadable executables are reported
  as unavailable.
- **Lifecycle.** While monitoring, ArenaAntiCheat publishes a timestamped status
  file beside its executable. A game launched from that same directory logs
  when monitoring starts or stops. If a previously observed heartbeat disappears
  or becomes more than five seconds old, the game logs a warning and keeps running.
- **Logging.** `ArenaAntiCheat.log` records Unix timestamps in milliseconds,
  categories, severities, and descriptions. The GUI shows the last five events and
  the violation count for the current run. ArenaCheat presence produces no event.

## Limitations

The manifest and heartbeat are local development files without authentication.
A matching digest confirms only that the on-disk executable matches the
manifest available to the monitor. It does not verify loaded memory or establish
who produced either file. Keep the original manifest when comparing a build.
The status files are intended for one monitor instance per output directory.
Separate Debug and Release binaries can be detected across their standard build
directories, but the heartbeat is shared only by binaries launched from the same
directory. Missing OS permissions can prevent process identity queries. The GUI
observes and reports results without enforcing them.

Run the integrity, lifecycle parsing, and existing regression tests with:

```sh
cmake --build --preset debug
ctest --preset debug
cmake --build --preset release
ctest --preset release
```
