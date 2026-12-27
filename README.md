# ClockCG

An analog and digital desktop clock drawn with OpenGL. It began as a college computer graphics project and was rebuilt as a portable C++17 app.

![ClockCG](docs/screenshot.png)

## Features

- Analog face with smooth or ticking second hand, plus digital time and date
- Stopwatch, countdown timer and daily alarm
- Time zones (fixed UTC offsets), 12 or 24 hour display
- Four colour themes, resizable window

## Build

Requires CMake 3.16+, a C++17 compiler and (Free)GLUT.

| System | Install the libraries |
|---|---|
| Ubuntu / Debian | `sudo apt install build-essential cmake freeglut3-dev` |
| macOS | `brew install cmake` (GLUT ships with the OS) |
| Windows | `vcpkg install freeglut`, then pass the vcpkg toolchain file to CMake |

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/clockcg
```

## Use

| Key | Action |
|---|---|
| `S` / `R` | Start or pause, reset the stopwatch |
| `1` / `5` | Start a 1 or 5 minute timer |
| `0` | Cancel timer and alarm |
| `Z` | Next time zone |
| `F` | 12 or 24 hour |
| `M` | Smooth or ticking seconds |
| `T`, left click | Next theme |
| `H` | Help |
| Right click | Menu |
| `Esc` | Quit |

Options: `--alarm HH:MM`, `--timer SECONDS`, `--24h`, `--theme 0-3`.

The alarm and timer flash the window and send the terminal bell while the app is running.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) and [CHANGELOG.md](CHANGELOG.md).
