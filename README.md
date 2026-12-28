# CONTRACT: ZERO

A single-player, top-down gun-fu action game for Windows 10/11. Native C++20, raylib 5.5, Box2D 3.1, GLSL. No engine, no asset files: every sprite is painted and every sound synthesised by the program itself.

Twelve killers signed a tontine: the last one alive collects. ZERO walked away and was struck from the register. Tonight somebody has written the name back in.

## Play

1. Download `dist/ContractZero-Windows-x64.zip` and unzip it anywhere.
2. Run `ContractZero.exe`. Nothing to install; there are no DLLs.

Needs a 64-bit PC with OpenGL 3.3. The exe is not code-signed, so Windows SmartScreen may show "unknown publisher"; choose **More info > Run anyway**. Saves go to a `saves` folder beside the exe, or `%APPDATA%\ContractZero` if that folder cannot be written.

## Controls (all rebindable)

| | | | |
|---|---|---|---|
| WASD | Move | F | Strike |
| Mouse | Aim | G | Disarm, then grab as a shield, then shove |
| LMB / RMB | Fire / steady aim | V | Finisher (changes with weapon and surroundings) |
| R | Reload | E | Interact, pick up, throw furniture |
| 1-4, wheel | Switch weapon | T | Throw knife or grenade; throws the gun if you have none |
| Shift | Sprint | Q | Focus (slow motion) |
| Space | Roll, vault, dive through glass | Z / X | Lean |
| Ctrl | Crouch, take cover; slide while sprinting | Tab | Tactical map |
| `` `/~ `` | Hidden system override menu, behind a keypad (fallback F10) | F11 | Fullscreen |

Finishing people restores health and focus. An amber key over an enemy means a finisher is ready.

## Contents

Ten-mission campaign with two endings, mission replay, free play, safehouse, training arena, endless survival with local records, 20 usable weapons and throwables with upgrades, attachments and finishes, six outfits, 20 folios to find, four difficulties, 20 contextual finishers.

## Build

Ubuntu 24.04 or similar:

```sh
sudo apt install build-essential curl zip g++-mingw-w64-x86-64-posix libgl1-mesa-dev libx11-dev \
     libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libasound2-dev wine64
make deps        # raylib 5.5 and Box2D 3.1, checksummed
make linux       # build/linux/ContractZero
make windows     # build/windows/ContractZero.exe (static)
make test        # full automated suite, headless
make wine-test   # quick suite against the Windows exe
make package     # dist/ContractZero-Windows-x64.zip
```

If Wine aborts with `free(): invalid pointer`, start it from a clean environment (`env -i PATH=$PATH HOME=$HOME DISPLAY=$DISPLAY wine ...`).

## Source files

| File | Purpose |
|---|---|
| `main.cpp` | Window, main loop, command-line tools |
| `core.cpp` | RNG, formatting, keyboard and mouse polling |
| `game.cpp` | Screen flow, camera, cutscenes, checkpoints, results |
| `world.cpp` | Simulation step, time scaling, navigation, sight, particles |
| `physics.cpp` / `ragdoll.cpp` | Box2D wrapper / ten-body active ragdoll and balance |
| `character.cpp` / `animation.cpp` | Shared body logic / procedural 3D poses and IK |
| `player.cpp` | Input to action |
| `combat.cpp` / `weapons.cpp` / `gunfu.cpp` | Bullets, melee, damage / weapon table / disarms, shields, finishers |
| `enemies.cpp` / `enemy_ai.cpp` | Archetypes and bosses / senses, tactics, boss behaviour |
| `environment.cpp` | Props, doors, glass, alarms, lights, interaction, impacts |
| `levels.cpp` / `missions.cpp` / `mission_runtime.cpp` | Maps / story and objectives / objective logic, survival, training |
| `procedural_art.cpp` | Paints the sprite atlas with normals |
| `renderer.cpp` / `world_draw.cpp` / `shaders.cpp` | Passes / scene to sprites / shader loading |
| `audio.cpp` | Sound and music synthesis |
| `ui.cpp` / `screens.cpp` | Widgets / menus, HUD, map |
| `progression.cpp` / `save_system.cpp` | Shop and unlocks / checksummed saves |
| `cheat_menu.cpp` / `developer_tools.cpp` | Override menu / diagnostics |
| `test_bot.cpp` | Autopilot and test suites |

See `DEVELOPMENT.md` for how the systems fit together.
