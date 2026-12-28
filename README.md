# Max's Redstone Engine

A custom C++ game engine project targeting a future first-person shooter.

## Goal

Build a performant, modular engine that can evolve from a simple FPS prototype into larger multiplayer shooter systems.

## Week 1-4 Plan

### Week 1: Foundation
- Set up CMake project structure and build targets.
- Implement basic `Core::Application` loop.
- Add logging and high-resolution timer utility.
- Define coding conventions and folder architecture.

Deliverable: console app with stable frame loop.

### Week 2: Platform + Input
- Create platform layer (`Platform/Windows`) for window lifecycle.
- Add keyboard/mouse input abstraction.
- Implement fixed timestep update path (gameplay) + variable render path.

Deliverable: windowed app with input events and camera-look-ready mouse data.

### Week 3: Rendering Bootstrap
- Initialize graphics backend abstraction (`RHI`).
- Start with a minimal API backend (DirectX 12 or Vulkan later).
- Draw first frame clear color and debug triangle.

Deliverable: rendered frame + debug overlay text hook.

### Week 4: FPS Vertical Slice Skeleton
- Add `World`, `Entity`, and `Component` basics.
- Implement FPS camera and movement controller.
- Add simple hitscan prototype (ray test stub).

Deliverable: walkable test scene with FPS camera/controller.

## Suggested Long-Term Milestones

1. `M1` Core engine loop + window + input + renderer bootstrap.
2. `M2` Scene system + ECS + resource/asset loaders.
3. `M3` Physics + collision + character controller.
4. `M4` Weapons, animation graph, and audio.
5. `M5` Networking (client prediction + lag compensation).
6. `M6` Dedicated server, replay tools, and map streaming.

## Build

```powershell
cmake -S . -B build
cmake --build build --config Debug
```

Run executable from `build`.

## Layout

- `engine/`: the Redstone engine, with a DirectX 12 renderer.
- `apps/sandbox/`: test program that shows a textured cube (`redstone_sandbox.exe`).
- `tests/`: run with `ctest --test-dir out/build/dx12 --output-on-failure`

Physics, audio, assets and tools in `engine/src` are still unbuilt scaffolds. This repository contains no game.

## Building and controls

```
cmake -S . -B out/build
cmake --build out/build --config Release
```

Sandbox keys: F2 VSync, F3 stress test, F11 fullscreen, Esc quit. Benchmark Release builds only.
