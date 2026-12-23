# ClockCG

A small Windows desktop clock simulation using OpenGL and GLUT. The hands follow the computer's local time.

## Build and run

This repository contains a legacy Visual C++ solution (`clock final.sln`) created with Visual Studio 2010-era project settings.

1. On Windows, install Visual Studio with the **Desktop development with C++** workload.
2. Install a GLUT implementation such as FreeGLUT and configure the project to find its headers and libraries. The project includes `<GL/glut.h>`; the required GLUT files are not bundled here.
3. Open `clock final.sln` in Visual Studio. If using a newer Visual Studio release, retarget the project when prompted.
4. Select the **Win32** platform and a **Debug** or **Release** configuration, then build and run.

The checked-in Visual Studio project is the supported build path. It has not been validated with a current compiler.

## Controls

- **Right-click:** open the menu to choose a background color or quit.
- **Left-click:** cycle forward through background colors.
- **Middle-click:** reset the background to black.
- **Period (.):** cycle forward through background colors.
- **Comma (,):** cycle backward through background colors.
- **Esc:** quit.

## Project files

- `clock final/clock final.cpp` contains the clock rendering, timer, and input handlers.
- `clock final/clock final.vcxproj` and `clock final.sln` are the Visual Studio project and solution.
- `clock final/stdafx.h` and `clock final/stdafx.cpp` support the project's precompiled header.
