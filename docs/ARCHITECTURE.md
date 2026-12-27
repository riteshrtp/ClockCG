# Architecture

| Path | Role |
|---|---|
| `src/clock_core.*` | Hand angles, formatting, stopwatch, countdown, alarm. No graphics code. |
| `src/main.cpp` | GLUT window, drawing and input. |
| `tests/` | Unit tests for the core, run by CTest. |

Keep time logic in the core so it stays testable without a display.

Time zones are fixed offsets and ignore daylight saving. Only "Local" follows the operating system's rules.
