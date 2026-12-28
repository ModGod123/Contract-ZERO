# Development notes

## Frame
`main` polls input into an `Input` struct, `Game::update` runs menus or `World::update`, then `Renderer` draws and `Game::drawUI` paints the interface. `World` never touches the window, so the same code runs headless for tests. The bot fills the same `Input` struct a person does.

## Time
The world, the player and the interface run on separate clocks. Focus slows the world to `cheats.slowInt` and the player to about 0.62, while aiming stays in real time. The player shares one Box2D world with everyone else, so their velocity is scaled by the ratio of the two clocks before each step.

## Bodies
- **Standing** characters are a Box2D circle plus a procedural 3D skeleton (`Pose` to `Skel`) with two-bone IK. Gait, weapon holds, reloads, strikes and rolls are functions, not frames.
- **Balance** is a real inverted pendulum. Hits push the chest away from the feet; leg muscles resist up to a limit. Past it the character falls.
- **Falling** hands over to ten Box2D bodies and nine revolute joints. Joint motors act as muscles steering towards goals: brace, curl, crawl, push up. Dead bodies lose muscle tone. The living blend back into a get-up animation.
- The view is top-down, so Box2D's plane is the floor and its gravity is zero. Weight appears as floor friction on ragdolls and furniture and as height integrated separately for jumps, casings, grenades and drops. This is a hybrid by design.

## Combat
Bullets are swept rays each step. Low furniture stops a bullet only when it shelters someone crouched behind it or is what you aimed at. Finishers are data (`FINS` in `gunfu.cpp`): phases with a pose for each fighter, spacing and an event. Selection scores weapon, walls, glass, tables, cars, pits, bottles, facing and what was used recently.

## AI
Senses run at about 10 Hz per enemy, movement every frame. States: idle, patrol, investigate, combat, search, retreat, flee, calling. In combat, squads deal out hold, push, flank and suppress roles. Attack tokens limit simultaneous shooters. Difficulty changes reaction, aim, sight, aggression, coordination, tokens and incoming damage, never enemy health.

## Rendering, 640x360
1. G-buffer: albedo, normal + height, emission + gloss, from one atlas in one batch.
2. Lights: each is a fan clipped by walls (visibility polygon) with normal mapping, wet specular and height-field shadows from people and props.
3. Fog and ambient, sight mask, puddle glow. 4. Bloom. 5. Grade and focus effects. 6. UI, then an integer or fitted upscale.

`shadows.fs` is spliced into `lighting.fs`. All GLSL is embedded into the executable at build time.

## Data on disk
`saves/profile.sav` is text with an FNV checksum. A save is written to a temporary file, read back, then swapped in; the last good file becomes `.bak`. A damaged file falls back to the backup; if both are damaged the bad file is kept as `.corrupt`. Every value is clamped on load. Checkpoints are taken at each objective and kept in memory only.

## Override menu
`cheatTable()` in `cheat_menu.cpp` is the single list behind the menu, presets, persistence, reset and tests. Gameplay code reads the `cheats` struct directly. Opening it always shows a keypad first; only a hash of the code is in the source, which deters casual use but is not real security. To add one: a field in `cheats.hpp`, a table row, and the line of gameplay that reads it.

## Tests
`ContractZero --bot <suite>`: `all quick menus save weapons gunfu ai cheats campaign campaign1 balance survival`, or `m1` to `m10` for one mission. Other tools are listed at the top of `main.cpp`.
- `campaign` plays all ten missions with an invulnerable bot and fails on stuck states, unreachable objectives or non-finite state.
- `balance` plays mortal, without cover, and reports deaths. It is information, not a pass/fail check.

## Adding a mission
Write a builder in `levels.cpp` (tile coordinates; enemy groups of 10 and above wait for an objective to call them), add its entry to `MISSIONS`, then run `--bot campaign1`.
