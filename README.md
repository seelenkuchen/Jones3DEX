<div align="center">

# Jones3D EX
### An enhanced source port of the Jones3D engine

![Indy with the lighter in the Palawan volcano, rendered by Jones3D EX at 2560x1440](Docs/References/shadows/hero-volcano.png)

**[Roadmap](Docs/Roadmap.md)** • **[Architecture](Docs/arc42/README.md)** • **[Building](#building)** • **[Changelog](CHANGELOG.md)**

[![License: AGPL v3](https://img.shields.io/badge/license-AGPL%20v3-0f766e?style=flat-square)](LICENSE)
[![Babylon Engine: MPL 2.0](https://img.shields.io/badge/Babylon%20Engine-MPL%202.0-1d4ed8?style=flat-square)](Docs/arc42/09-decisions/ADR-0008-babylon-license.md)

</div>

## Overview

**Jones3D EX** is an enhanced source port of **Jones3D**, the engine of ***Indiana Jones and the Infernal
Machine*** (1999). Its goal is the original game on Windows, Linux and macOS, with a modern renderer and audio,
using the player's own game data and savegames.

It follows the model of the Kex engine behind Nightdive Studios' remasters: the restored original game logic
runs on a separate, game-agnostic platform framework. Here that framework is the **Babylon Engine**:

| Part | What it does | Language | License |
|---|---|---|---|
| Game | The restored Jones3D and Sith game logic: worlds, physics, AI, COG scripts, savegames | C11 | AGPL-3.0 |
| Babylon Engine | Window, input, timing, files, rendering, audio, settings, behind portable interfaces | C++ | MPL-2.0 |

Gameplay is measured against the original release: headless runs replay savegames with scripted input and
compare the simulation frame by frame. The quality-of-life changes inherited from OpenJones3D are on by
default, and each can be switched back to retail behavior. Presentation is free to improve.

This repository does **not** include any game assets. You need a legal copy of the game, for example from
[Steam](https://store.steampowered.com/app/904540) or [GOG](https://www.gog.com/en/game/indiana_jones_and_the_infernal_machine).

## Playing

Jones3D EX is not a standalone game: you need your own copy of *Indiana Jones and the Infernal Machine*.
Release packages are available for Linux (AppImage) and Windows (installer or zip, 64-bit). The Windows installer
is an MSI that updates an existing install in place and keeps saves and settings. On first start a setup wizard
copies the game files from an installed Steam or GOG copy, a GOG
installer file, the CDs, or a folder you choose. The [install guide](Docs/Install.md) covers downloading,
updating, the setup wizard, where saves go, and troubleshooting.

## Status

Jones3D EX is at the start of its own road. See the [roadmap](Docs/Roadmap.md).

- **Runs headless today:** on Linux and other systems, 32-bit and 64-bit, and on 64-bit Windows, without a
  window or sound. This is what the behavior checks use.
- **Renders the game:** the Babylon column draws the 3D scene, the 2D layer, HUD and console text, and the intro
  movie on Vulkan, Direct3D 12 or Metal, whichever the system provides.
- **Playable:** the windowed Babylon build plays with sound (through miniaudio), saving with thumbnails and
  the in-game menus. The Win32 and DirectX 9 build inherited from OpenJones3D is gone
  ([ADR-0011](Docs/arc42/09-decisions/ADR-0011-retire-win32-directx.md)).
- **Released:** `v0.11.0` (2026-12-31), which adds a quick inventory row, healing items on the weapon wheel for the
  keyboard, mouse control in the menus and an MSI installer for Windows. `v0.10.4` (2026-12-30) keeps switches,
  buttons and doors usable after loading a save, restarting or entering a new level. `v0.10.3` (2026-12-29) no longer
  overloads the graphics driver while large levels load.
  `v0.10.2` (2026-12-29) writes a log of every run, says so when the graphics card stops
  responding, and fixes the raft's wake and several graphics errors. `v0.10.0` (2026-12-27) added a weapon wheel with a
  healing page, easier climbing, a D-pad display, inverted camera axes and working quick save and quick load. `v0.9.1` (2026-12-26) fixed level intros that hung
  without Indy after a level change and the mouse camera stopping at the screen edge. `v0.9.0` (2026-12-25) brought over the particle system, firelight, starry sky and minecar lamps
  of the Nintendo 64 version and made water ripple properly. `v0.8.1` (2026-12-23) fixed a memory leak that grew the whole time the game
  ran, lost level shadows, the lens flare on walls and the first beta feedback (F10 console, gamepad bindings,
  jeep boost). `v0.8.0-beta` (2026-12-07) added support for the German community patch: the game data is
  recognized, and the menus and button hints are German with German data. `v0.7.1-hotfix-3` (2026-12-07) fixed
  the Temple level intro aborting with the fixed tick. `v0.7.1-hotfix-2` (2026-12-05) fixed loading and saving with the fixed tick: Indy
  misplaced after a load in the same level, and a Load from "Game over" that looped. `v0.7.1-hotfix-1` fixed the
  Tian Shan raft softlock in `v0.7.1-beta` (2026-12-01). 0.7.1 has the M11 shadows (contact, character, light and torch shadows), as a Linux AppImage and a
  Windows setup or zip. The first start's setup wizard installs the game data into `GameData` from Steam, GOG, a
  GOG installer file, the CDs or a chosen folder.
- **Next:** M12, Babylon extras: a visible console, modding and Babylon in its own repository.

## Enhancements

Every enhancement is a row in **Options** and is on by default in the Enhanced profile. The Retail profile turns
them off and keeps the original look and behavior. The graphics options are presentation only: they never change
the simulation, and the headless traces stay identical. The [changelog](CHANGELOG.md) has the details and the
`Jones.cfg` key of each one.

### Graphics

- **Resolution and image quality:** any resolution and aspect ratio, with hor+ widescreen and a 16:9 HUD safe area
  on ultrawide screens. Render scale from 50 to 200 percent, SMAA anti-aliasing, CAS sharpening, anisotropic
  filtering up to 16x, generated mipmaps and a field-of-view slider. A **Crisp pixels** row brings back the
  original blocky textures. The HUD and every menu draw sharp at the window's native resolution.
- **Lighting and shadows:** dynamic lights computed per pixel, baked light blended smoothly across large polygons,
  real character shadows from a 2048 shadow map in place of the blob, overhangs and ledges shading the characters,
  contact shadows that ground characters and props, and screen-space ambient occlusion.
- **Colour and tone:** an HDR scene with Neutral or Filmic tone mapping, exposure, a brightness calibration
  screen on first start, and colour grading presets.
- **Atmosphere:** bloom, light shafts and a lens flare from the sky, animated water ripples, drifting snow, sparks and
  shards that fly apart, firelight that flickers, stars on the night sky and minecar lamps that follow the speed.
- **Camera:** depth of field for cutscenes and the far background, motion blur, and optional vignette and film
  grain.
- **Frame rate:** a fixed 50 Hz simulation tick with interpolated drawing, so motion stays smooth at any refresh
  rate, jumps and falls without stutter, and a frame rate limit from 30 fps to unlimited.

### Controls

- **Modern controls:** camera-relative movement, a free camera on the mouse or right stick, target lock, quick
  steps, and swimming that steers with the camera. The keyboard and the gamepad each choose Classic or Modern.
- **Quick whip** on LB (Modern gamepad) or E (Modern keyboard, when E is unbound): the whip is in hand at once,
  cracks or swings, and the previous weapon is back when the attack ends.
- **Easier climbing:** Indy grabs ledges in the air and pushes or pulls blocks from a less exact position, and lines up
  with a block before he climbs it. Off in Retail.
- **Interaction prompts** show the input icon for Use, Pick up, Push, Pull, Climb and Swing when Indy can act.
- Gamepads always work alongside the keyboard and mouse, with rumble and a gamepad-friendly inventory.
- **Button Layout** screens for the controller and for keyboard and mouse rebind every action.
- **Camera axes:** **Options > Controls** has Invert Y axis and Invert X axis for the right stick's camera in the
  Modern gamepad style, and Invert mouse Y axis and Invert mouse X axis for the mouse camera in the Modern keyboard
  and mouse style. Off by default.
- **Quick save:** F5 saves and F8 loads, as in the original game, and the pause menu has a Quick Save row. A key
  bound to an action stays that action's.
- **D-pad display:** a small cross at the bottom right shows what the D-pad does: lighter up, health item with its count
  down, the two weapon slots left and right, and the weapon in hand in the middle. The icons stay the same while Indy
  climbs, swings or swims and cannot use them. **Options > Gameplay** shows it always at full strength, dims it like
  the health indicator when unused (the default) or turns it off. Off in Retail.

| D-pad display | Button Layout |
|---|---|
| ![Indy with the revolver and the D-pad display cross at the bottom right](Docs/References/controls/dpad-display.webp) | ![The Button Layout screen for the controller, each button joined by a line to its action](Docs/References/controls/button-layout.webp) |

### Weapon wheel and healing items

- **Weapon wheel:** hold Y on a gamepad in the Modern style and point with the left stick, or in the Modern keyboard
  style hold Q (when Q is unbound) for the weapons and hold the Health key (H) for the healing page, and point with
  the mouse. Release to pick. The mouse wheel switches between the weapons and the healing page, and the right mouse
  button sets the quick-heal item. The game slows down while the wheel is open, and a tap of Y, Q or the Health key
  still draws, holsters or heals. Off in Retail.
- **D-pad weapon slots:** press D-pad left or right while a weapon is marked in the wheel to put it on that button.
  After that, the button draws it directly, and pressing it again puts the weapon away. A weapon sits in one slot at
  a time, and the slots are saved with the game. A slot stays empty while Indy does not have its weapon, and fills
  again when he finds it.
- **Healing item choice:** with the weapon wheel open, D-pad down on a gamepad shows the healing page with the five
  healing items and D-pad up returns to the weapons; on the keyboard, holding the Health key opens the wheel on that
  page and the mouse wheel switches pages. Point and release Y, Q or the Health key to use an item, or press D-pad
  down on it or right-click it to set the quick-heal item, and again on that item for Automatic. Items Indy does not
  have and the poison kit while he is not poisoned are dimmed and cannot be used. With the wheel closed D-pad down or
  the Health key uses the set item or the automatic order, and the choice is saved with the game. Off in Retail.

<p align="center"><img src="Docs/References/controls/weapon-wheel-clip.webp" width="720" alt="The wheel opens, the revolver is put on D-pad left and drawn, then the healing page opens, First Aid is set for quick healing and the Trauma Kit is used"></p>

| Weapon wheel | Healing page |
|---|---|
| ![The weapon wheel with the revolver marked, D-pad signs on the two assigned weapons and the hint lines](Docs/References/controls/weapon-wheel.webp) | ![The healing page with First Aid marked and set and the poison kit dimmed because Indy is not poisoned](Docs/References/controls/healing-page.webp) |

The small D-pad signs on the wheel mark what is on the D-pad. Indy got all twelve weapons and healing items for these test shots ([details](Docs/References/controls/README.md)).

### Inventory

The inventory key now opens one quick row with the items Indy carries, instead of the slow original menu. The game is paused
and dimmed behind it.

- **Choose and use:** go through the row with left and right, the mouse wheel, the stick or the D-pad. Enter or A uses the
  marked item. The inventory key, Escape or B closes the row.
- **Put away:** choosing an item Indy already holds, such as the lighter or an Infernal Machine part, puts it away again.
- **Treasures and money:** a small panel at the bottom right shows how many treasures Indy has found and his money.
- **When it is on:** the row needs the weapon wheel and Modern controls. **Options > Gameplay > New inventory** turns it off.
  With Classic controls, without the wheel and in Retail the original inventory opens.

In the clip, Indy opens the row, takes Azerim's Part in hand and then puts it away again.

<p align="center"><img src="Docs/References/controls/inventory-clip.webp" width="720" alt="The inventory row opens, the choice moves along the items, Azerim's Part is taken in hand, and the row is opened again to put it away"></p>

| Inventory row | Put away |
|---|---|
| ![The inventory row with fourteen items, the stowed raft marked, and the panel with seven treasures and $4250](Docs/References/controls/inventory-row.webp) | ![Azerim's Part in Indy's hand and marked in the row, the hint line says Put away](Docs/References/controls/inventory-put-away.webp) |

Indy got the items, treasures and money for these test shots ([details](Docs/References/controls/README.md)).

### Menus

- In-game menus replace the original Windows dialogs: a main menu, a pause menu, one tabbed Options screen,
  save and load screens with thumbnails, statistics and the store.
- **Mouse in the menus:** pointing at a row highlights it, and clicking chooses it. The plus and minus signs
  on quantities and the arrows on choices can be clicked and held. With the Modern keyboard style, W, A, S
  and D move through the menus too.

### Setup and saving

- A **setup wizard** on first start copies the game files from an installed Steam or GOG copy, a GOG installer
  file, the two CDs or any folder. **Options > Game data** runs it again later.
- Settings and saves go to a per-user folder, so the game runs from a read-only install. The Linux AppImage and the
  Windows packages need nothing else installed.

### Platform

- 64-bit Linux and Windows, rendering on Vulkan, Direct3D 12 or Metal through SDL3 GPU, with sound through
  miniaudio.
- Many bug and crash fixes, from OpenJones3D and new ones. A headless build replays savegames deterministically,
  and the behavior checks compare it frame by frame.

## Screenshots

The same moment rendered twice at 1920x1080 by the current build. The left image has every graphics enhancement off,
which is the original look; the right one uses the Enhanced defaults. More frames and the settings used are in the
[overview set](Docs/References/overview/README.md).

| Classic look | Enhanced defaults |
|---|---|
| ![Ruins, classic look](Docs/References/overview/ruins-classic.png) | ![Ruins, Enhanced defaults](Docs/References/overview/ruins-enhanced.png) |
| ![Canyon, classic look](Docs/References/overview/canyon-pillar-classic.png) | ![Canyon, Enhanced defaults](Docs/References/overview/canyon-pillar-enhanced.png) |
| ![Indy close up, classic look](Docs/References/overview/indy-classic.png) | ![Indy close up, Enhanced defaults](Docs/References/overview/indy-enhanced.png) |

In the Enhanced images Indy casts a real shadow in place of the old blob, his hat shades his face, and the
overhead light shades his figure. Ambient occlusion darkens the creases of the rock, and bloom and light shafts
soften the bright sky.

### Shadows

Indy and the other characters now cast real shadows: from the overhead light, from the level geometry around them,
from the lighter and from wall torches and lamps. These frames come from the current build at 2560x1440, each pair
the same moment with every shadow option off and with the Enhanced defaults
([details](Docs/References/shadows/README.md)).

| Shadows off | Shadows on |
|---|---|
| ![Indy in the volcano, shadows off](Docs/References/shadows/volcano-indy-off.png) | ![Indy in the volcano, his shadow falls across the floor](Docs/References/shadows/volcano-indy-on.png) |
| ![The canyon gap, shadows off](Docs/References/shadows/canyon-off.png) | ![The canyon gap, the cliff shades Indy](Docs/References/shadows/canyon-on.png) |
| ![Indy holding the lighter, light shadows off](Docs/References/M11.4/lighter-indy-off.png) | ![Indy holding the lighter, his body shadows the floor away from the flame](Docs/References/M11.4/lighter-indy-on.png) |

### In motion

These effects bring over the particle system, firelight, starry sky and minecar lamps of the Nintendo 64 version, rebuilt
from scratch without its code or data.

Snow falls as single drifting flakes, breaking glass flies apart in turning shards, big explosions throw out a ring of
embers, and flames flicker like flames: Indy's lighter, wall torches and open fires. With the options off each burst
is one flat clump and the lighter burns with a steady light. A minecar's lamps get brighter with its speed and the red
one glows on the track behind it. The night sky at sea has real stars. Each pair is the same moment with the options off and on; the glass, the explosion and
the minecar ride are staged test shots ([details](Docs/References/effects/README.md)).

| Off | On |
|---|---|
| ![Shambala, original snow](Docs/References/effects/snow-off.webp) | ![Shambala, drifting snowflakes](Docs/References/effects/snow-on.webp) |
| ![Breaking glass as one clump](Docs/References/effects/glass-off.webp) | ![Breaking glass as single shards](Docs/References/effects/glass-on.webp) |
| ![Explosion, original](Docs/References/effects/explosion-off.webp) | ![Explosion with a ring of embers](Docs/References/effects/explosion-on.webp) |
| ![Lighter with a steady flame and light](Docs/References/effects/lighter-off.webp) | ![Lighter with a flickering flame and light](Docs/References/effects/lighter-on.webp) |
| ![Minecar with steady lamps](Docs/References/effects/minecar-off.webp) | ![Minecar at speed, its red lamp glows on the track](Docs/References/effects/minecar-on.webp) |
| ![The night sky at sea, original](Docs/References/effects/sky-off.webp) | ![The night sky at sea with real stars](Docs/References/effects/sky-on.webp) |

### Menus

The redesigned menus (M7.6), captured from the windowed Babylon build; the [full set](Docs/References/M7.6/README.md)
has ten screens, and the [M7 set](Docs/References/M7/README.md) shows the first version.

| Main menu | Pause menu |
|---|---|
| ![Main menu](Docs/References/M7.6/main-menu.png) | ![Pause menu](Docs/References/M7.6/pause-menu.png) |

| Options | Save game |
|---|---|
| ![Options, Display tab](Docs/References/M7.6/options-display.png) | ![Save game](Docs/References/M7.6/save-game.png) |

## The Babylon Engine

Babylon lives in [`Babylon/`](Babylon/README.md) and knows nothing about Jones3D: it never includes game code
and never names a game concept, so it can be built and tested on its own. It is a set of small modules, each one
CMake target that hides one platform decision:

| Module | What it hides |
|---|---|
| `core`, `log` | Assertions, version, logging with pluggable sinks |
| `time` | The clock; the Null clock steps a fixed amount per frame, which keeps headless runs deterministic |
| `files` | Host file access, the base path and the per-user writable directory |
| `platform`, `input` | Windows and OS events, and the per-frame input state built from them |
| `cvars` | Named, typed settings with defaults, ranges and change callbacks |
| `render` | The GPU: textures, buffers, pipelines and one command list per frame, on SDL3 GPU (Vulkan, Direct3D 12, Metal) |
| `audio` | The sound device: output device choice, sounds, voices, 3D and streaming voices, on miniaudio with a Null backend |
| `ui` | Menu screens: widgets, layout, focus, keyboard/mouse/gamepad navigation and cvar binding |
| `postfx` | Full-screen post-processing: a chain of effects over the rendered scene, with vignette, film grain and contact shadows so far |

Each module that touches the system has an SDL3 backend and a Null backend that keeps the same contract without a
device. The game reaches Babylon through a thin adapter in `Libs/std`, which keeps the original function names and behavior, so
the restored code above it barely changes. Tests run each interface against every backend; the render
tests also run on a software Vulkan driver in CI. The rules are in
[Babylon-Design-Rules.md](Docs/arc42/08-crosscutting/Babylon-Design-Rules.md) and the
[decisions](Docs/arc42/09-decisions/README.md).

### What the new renderer adds

The original engine lights the world on the CPU, one brightness value per vertex, and the GPU only blends those
values across each triangle. The Babylon renderer draws the same picture, and also receives the direction every
surface faces (its normal). The right image shows that second output, with direction encoded as colour: floors
facing up are green, walls show their orientation, and Indy is shaded smoothly from his model's normals.

| What you see | What the renderer also knows |
|---|---|
| ![A frame of the Canyonlands level](Docs/References/M6.9b/color-01660.png) | ![The same frame's surface normals](Docs/References/M6.9b/normals-01660.png) |

With normals and depth per pixel, the renderer can do what the original never could: dynamic lights computed per
pixel (M10), screen-space ambient occlusion (M9) and, since M11.1, contact shadows. These darken surfaces whose short
path toward a fixed overhead light is blocked, so Indy's hat shades his face and his legs cast a soft shadow on the
ground ([more frames](Docs/References/M11.1/README.md)):

| Contact shadows off | Contact shadows on |
|---|---|
| ![Indy without contact shadows](Docs/References/M11.1/regress-indy-off.png) | ![Indy with contact shadows](Docs/References/M11.1/regress-indy-on.png) |

All of it is presentation only: the simulation and the headless traces are unchanged, and the Retail profile keeps
the classic look.

## Where it comes from

Jones3D EX is a hard fork of [OpenJones3D](https://github.com/smlu/OpenJones3D), which rebuilt the engine
function by function from the retail executable, using IDA, Ghidra, debug symbols and related projects such as
[OpenJKDF2](https://github.com/shinyquagsire23/OpenJKDF2). OpenJones3D completed that reconstruction. Its
compatibility rules (hooks into the original executable, retail addresses, frozen memory layouts) existed to
check it, and are dropped here so the engine can move onto a new platform layer. The last state compatible
with OpenJones3D is tagged `upstream-compatible-final`. The reasons are in
[ADR-0001](Docs/arc42/09-decisions/ADR-0001-hard-fork.md) and
[ADR-0004](Docs/arc42/09-decisions/ADR-0004-drop-binary-compatibility.md).

Inherited from OpenJones3D, among others: widescreen and high resolutions (in its DirectX 9 renderer, which
the Babylon renderer replaces), `Jones.cfg` instead of the Windows Registry, high-precision frame timing, more
sound channels, restored console commands and COG functions, and many bug and crash fixes. See
[CHANGELOG.md](CHANGELOG.md).

<a id="building"></a>
## Building

CMake 3.15 or newer is required.

### Linux and other systems (headless)

```bash
cmake -S . -B build/native -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug
cmake --build build/native
ctest --test-dir build/native --output-on-failure -L unit
```

This builds the unit tests and `Jones3D-headless`, which runs the game without window or sound:

```bash
cd <game>/Resource
<repo>/build/native/Jones3D/Jones3D-headless --load ../SaveGames/<save>.nds --frames 1000 --state state.txt
```

Clang is the tested compiler. GCC works but needs extra flags for now, see
[chapter 11](Docs/arc42/11-risks-and-technical-debt.md). More build profiles and the test workflow are in [Docs/Testing.md](Docs/Testing.md).

### Windows (64-bit)

Windows builds the Babylon column, as a 64-bit program only. With Visual Studio:

```bat
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DJONES3D_PLATFORM_BABYLON=ON
cmake --build build --config Release
```

With MinGW-w64 (x86_64), from a Linux host:

```bash
cmake -S . -B build/win64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-x86_64.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/win64
```

Both produce `Jones3D-headless.exe` and the windowed `Jones3D.exe`, which plays the game with sound, saving
and the in-game menus. 32-bit Windows is not supported.

## Documentation

- [Architecture (arc42)](Docs/arc42/README.md): goals, constraints, building blocks, runtime, decisions
- [Roadmap](Docs/Roadmap.md): milestones and status
- [File formats](Docs/Formats/README.md), [COG scripting](Docs/COG/README.md), [Jones.cfg](Docs/Jones.cfg.md)
- [CONTRIBUTING.md](CONTRIBUTING.md): workflow, code style, commits
- [Testing.md](Docs/Testing.md): tests and how to run them

## License

The game code is licensed under the [GNU Affero General Public License v3.0](LICENSE), copyright OpenJones3D
contributors. The Babylon Engine in `Babylon/` is licensed separately under the Mozilla Public License 2.0, see
[ADR-0008](Docs/arc42/09-decisions/ADR-0008-babylon-license.md).

*Indiana Jones and the Infernal Machine* is © Lucasfilm Ltd. LucasArts, Indiana Jones and related properties are
trademarks of Lucasfilm Ltd. Jones3D EX is not affiliated with or endorsed by Lucasfilm, LucasArts, Disney or
Nightdive Studios.
