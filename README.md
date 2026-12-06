# ArenaLab

ArenaLab is an educational C++20 FPS. This repository also contains ArenaCheat,
a separate development application for isolated simulation scenarios and
read-only detection of a running ArenaLab game.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

## Run after building

Launch from the repository root using the paths for your build.

| Build | Linux | Windows with Visual Studio |
| --- | --- | --- |
| Debug game | `./build/debug/bin/ArenaLab` | `.\build\debug\bin\Debug\ArenaLab.exe` |
| ArenaCheat GUI | `./build/debug/bin/ArenaCheat` | `.\build\debug\bin\Debug\ArenaCheat.exe` |
| Release game | `./build/release/bin/ArenaLab` | `.\build\release\bin\Release\ArenaLab.exe` |

For the Release game, first run `cmake --preset release` and
`cmake --build --preset release`. On Windows with single-config Ninja, omit the
`Debug` or `Release` subfolder from the executable path.

If you built with `build-all.cmake`, use `build/debug-game/bin` for the Debug game
and `build/tools/bin` for ArenaCheat. Visual Studio adds a `Debug` subfolder there,
too. The Release path is the same.

ArenaLab runs on its own. In ArenaCheat, choose **Simulation** to try the
isolated scenarios or **Live game** to see whether ArenaLab is running.

See the [project guide](docs/README.md) for prerequisites, individual builds,
game controls, tool usage, and verification details.
