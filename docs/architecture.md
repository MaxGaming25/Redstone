# Architecture Notes

## Engine Layering
- `Core`: app loop, timing, logging, memory interfaces.
- `Platform`: windowing, input, OS details.
- `RHI`: render hardware interface abstraction.
- `Engine`: scene, ecs, asset systems.
- `Game`: FPS rules, weapons, game mode logic.

## First FPS Systems
- Player movement (walk, sprint, crouch, jump).
- Camera + recoil.
- Weapon fire pipeline (input -> trace -> damage event).
- Basic bot target to validate hit logic.
