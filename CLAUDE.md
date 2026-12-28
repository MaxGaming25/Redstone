# Max's Redstone Engine

## Project Purpose

This is a custom C++20 game engine that serves as the base for separate games. The project is currently a Windows-focused engine scaffold with a working application loop, platform layer, DirectX 12 renderer, physics hooks, asset/audio hooks, and development tools.

## Build

The project uses CMake and Visual Studio's bundled Ninja toolchain.

From PowerShell:

```powershell
Set-Location -LiteralPath "H:\Codex folder\Max's Redstone"
cmake -S . -B out/build/x64-Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build out/build/x64-Debug
```


## Source Layout

- `engine/src/Core`: application lifecycle and the main engine loop.
- `engine/src/Platform/Windows`: Win32 window, input, and Windows-specific integration.
- `engine/src/Engine`: ECS, world, and scene systems.
- `engine/src/Renderer`: DirectX 12 renderer.
- `engine/src/Physics`: physics world and character controller hooks.
- `engine/src/Assets`: asset pipeline and streaming hooks.
- `engine/src/Audio`: audio system hooks.
- `engine/src/Tools`: profiler, debug overlay, editor shell, and optimizer tools.
- `engine/include`: public headers matching the source module layout.
- `assets`: asset files (textures).
- `docs`: architecture and roadmap documentation.

## Important Files

- `CMakeLists.txt`: build target and source list.
- `engine/src/Core/Application.cpp`: application startup, loop, runtime update, and shutdown.
- `engine/src/Platform/Windows/WindowWin32.cpp`: window and input implementation.
- `docs/roadmap/phase_1_to_5_status.md`: current implementation status.

## Coding Rules

- Preserve the existing module boundaries.
- Use C++20 and keep code compatible with MSVC.
- Prefer small, testable systems over large classes.
- Do not add third-party dependencies without explaining why and updating `CMakeLists.txt`.
- Do not remove user-created files or unrelated changes.
- Keep Windows-specific code inside `engine/src/Platform/Windows` where practical.
- Build after changing C++ or CMake files.
- Update the relevant documentation when adding a new engine subsystem.

## Current Limitations

Several systems are integration scaffolds rather than production implementations. Networking, advanced rendering, full physics, animation, audio, and multiplayer server functionality still need real backends and tests.

## Collaboration Guidance

Before making broad architectural changes, inspect the existing implementation and explain the affected systems. For a new feature, identify the owning module, add the smallest working implementation, update CMake if needed, and verify a Debug build.
