# QOL And Compatibility

> **Partly historical.** The `j3dcore` hook layer described in the reconstruction section below was removed with
> binary compatibility ([ADR-0004](../09-decisions/ADR-0004-drop-binary-compatibility.md)). The compile-time QOL
> profile becomes individual runtime options, on by default ([ADR-0003](../09-decisions/ADR-0003-fidelity-split.md)).

This page documents how OpenJones3D preserves the original architecture while still adding modern behavior, fixes, and optional replacements under compile-time or runtime control.

Primary source files:

- [`Libs/j3dcore/j3d.h`](../../../Libs/j3dcore/j3d.h.in) (generated from `j3d.h.in`)
- [`CMakeLists.txt`](../../../CMakeLists.txt)
- [`Libs/sith/Engine/sithRender.h`](../../../Libs/sith/Engine/sithRender.h)
- [`Libs/sith/Engine/sithRender.c`](../../../Libs/sith/Engine/sithRender.c)
- [`Libs/std/General/stdConfig.c`](../../../Libs/std/General/stdConfig.c)
- [`Libs/std/General/stdPlatform.c`](../../../Libs/std/General/stdPlatform.c)
- [`Libs/sith/Engine/sithPhysics.c`](../../../Libs/sith/Engine/sithPhysics.c)
- [`Libs/sith/Devices/sithSound.h`](../../../Libs/sith/Devices/sithSound.h)
- [`Libs/sith/Devices/sithSoundMixer.c`](../../../Libs/sith/Devices/sithSoundMixer.c)
- [`Libs/sith/World/sithMaterial.c`](../../../Libs/sith/World/sithMaterial.c)
- [`Libs/sith/Engine/sithPuppet.c`](../../../Libs/sith/Engine/sithPuppet.c)

## Reconstruction First, Modernization Second

OpenJones3D is built around a simple principle:

- preserve the original module boundaries and runtime model
- reimplement original behavior faithfully
- add modern replacements as explicit, reviewable extensions

That is why the engine still looks like Jones3D/Sith internally instead of becoming a new engine with the same file formats.

## j3dcore and the former hook layer

During the reconstruction, `j3dcore` also held a compatibility layer: far-address declarations for the original
executable's globals, trampolines to original functions, and `J3D_HOOKFUNC` to patch original entry points so
they jumped into the new C code. That let functions be replaced one at a time inside the running retail game.

Jones3D EX removed that layer together with the injected build, the per-module `RTI/` address tables and the
`_InstallHooks` functions ([ADR-0004](../09-decisions/ADR-0004-drop-binary-compatibility.md)). The last state with
it is tagged `upstream-compatible-final`. `j3dcore` keeps the shared macros, sized types and the CRT shim.

## Compile-Time Profiles

The main build-time switches are:

- `JONES3D_QOL_IMPROVEMENTS`
- `JONES3D_SPEEDRUN_BUILD`
- `JONES3D_RUNTIME_GUARDS`

`J3D_QOL_VALUE(newValue, legacyValue)` is the main mechanism used inside the codebase to keep both the modernized and legacy behavior profiles available.

That means many OpenJones3D enhancements are not scattered as ad hoc one-off hacks. They are encoded as explicit compatibility-profile choices.

## Original Behavior Versus OpenJones3D Extensions

The following are some of the most important architecture-level or runtime-level differences.

| Area | Legacy / Original Direction | OpenJones3D Direction |
| --- | --- | --- |
| Graphics backend | DirectX 6.1c path only | DirectX 9 backend added, legacy DX6 path kept; both removed in M6.3, the Babylon renderer replaces them in M6 |
| Hook model | Original binary only | Hooks into the original executable during the reconstruction; removed in Jones3D EX |
| Configuration | Windows Registry | `Jones.cfg` JSON with registry fallback/migration |
| Off-screen thing/light traversal | Legacy DFS-like traversal | BFS traversal available and enabled by default under `QOL` |
| Thing/light collection distance | 8.0 / 8.0 default | 18.0 / 18.0 default under `QOL` |
| Timer source | `timeGetTime()` | `QueryPerformanceCounter()` under `QOL`; the Win32 timer branches went with the Win32 backend in M6.3, and the Null and Babylon columns use a monotonic clock |
| Player fixed-step physics | legacy-tuned 50 Hz behavior | unchanged: fixed 50 Hz in every build; the obsolete rate setting is ignored |
| Sound channels | small legacy limit | much larger simultaneous channel budget |
| SW mixer falloff default | linear | logarithmic under `QOL` |
| CND external materials/keyframes | disabled by default | enabled by default under `QOL` |

## COG Parser Compatibility

COG host-function and message registration is compatibility-sensitive. The global COG symbol table is used while scripts are parsed, not only when bytecode calls a host function at runtime.

If a source identifier is not found globally or locally, the parser creates a new local float symbol. If a later build registers that same name globally, the local placeholder is no longer created. For fresh play this may be harmless, but for savegame restore it can change the local symbol-table layout that `SITHDSS_COGSTATE` expects.

As a concrete example, suppose a retail-era INF script contains an undefined `DebugPrint` identifier. Retail treats it as an unknown name and gives the script a local float placeholder. If a newer build registers `debugprint` globally, the same source now binds to the global function symbol instead. That removes one local slot from the parsed script table, so an old savegame can replay its COG symbol values into the wrong symbols.

This is one of the places where a small scripting extension can have a larger compatibility effect than it first appears to have. The savegame issue usually surfaces later as invalid object references or cutscene/camera failures, while the root cause may be the earlier parse result.

## BFS Versus Legacy DFS-Like Sector Collection

This is one of the most important render-architecture changes.

Original direction:

- recursive DFS-like walk from the directly visible sectors
- sector marked on first encounter
- traversal order depends on adjoin order
- can under-collect nearby sectors if a worse path reaches them first

OpenJones3D direction:

- queue-based breadth-first walk
- nearer sectors are processed first
- less sensitive to path-order bias
- better at collecting neighboring sectors whose things/lights still affect the visible frame

Why it was added:

- visible geometry can depend on nearby sectors outside the immediate frustum-visible set
- dynamic lights can affect on-screen geometry from off-screen sectors
- some open or winding layouts benefit from a more stable traversal order

Architecturally, this change is still conservative. It does not replace the sector/adjoin model; it only changes how the secondary off-screen collection pass traverses that model.

## Configuration Architecture: Registry To Jones.cfg

OpenJones3D does not simply delete the original registry model. Instead:

1. the registry helper still starts
2. `stdConfig` opens or creates `Jones.cfg`
3. reads first consult JSON
4. missing keys fall back to mapped registry values
5. fallback values are written back into JSON automatically

This makes the engine more modular because subsystems can now read and write structured config keys directly without forcing all modern configuration through registry code.

It also preserves backward compatibility with existing installs that only have the original registry values.

## Timing Precision

Under `QOL`, [`stdPlatform_GetTimeMsec()`](../../../Libs/std/General/stdPlatform.c#L95) uses `QueryPerformanceCounter()` instead of `timeGetTime()`.

Why this matters architecturally:

- higher timing precision improves frame-time measurement quality
- the engine keeps the same millisecond-facing timing API, so higher layers do not change
- pause, frame timing, and event scheduling continue to work through the same interfaces

This is a good example of an implementation improvement that preserves the original subsystem boundaries.

## Fixed-Step Player Physics

The player detached-physics path already used fixed-step accumulation logic. OpenJones3D keeps that design, because it is part of the gameplay contract, but changes the default fixed-step frequency under `QOL`.

Why it matters:

- player motion is more sensitive to integration-rate error than many generic physics things
- a higher default fixed-step rate improves precision on modern systems
- the architecture remains compatible because the fixed-step accumulator model is unchanged

So this is an "original architecture preserved, implementation extended" change rather than a rewrite.

## Audio Budget And Falloff

The audio architecture is unchanged, but the defaults are expanded:

- `SITHSOUND_MAXCHANNELS` is much larger under `QOL`
- the software mixer defaults to logarithmic falloff instead of linear

Why this matters:

- the original low sound-channel budget can clip busy scenes
- newer hardware/runtime expectations make a larger channel budget reasonable
- the mixer layer already owns attenuation policy, so switching the default fits cleanly into the existing architecture

## External Resource Loading Defaults

Under `QOL`, external loading of certain CND-embedded resources is enabled by default:

- materials
- keyframes

Architecturally, this keeps the original "embedded resources in the world file" behavior available, but makes loose-file override paths easier to use for modding, testing, and iteration.

## Renderer Backends

The original renderer architecture is preserved as a layered stack. OpenJones3D added two lower backends, DirectX 6.1c and DirectX 9; both were removed in M6.3 ([ADR-0011](../09-decisions/ADR-0011-retire-win32-directx.md)). Since M6.6 the Babylon column renders through the Babylon renderer ([ADR-0025](../09-decisions/ADR-0025-babylon-render-interface.md)); the Null backend in `Libs/std/Null/` remains for headless runs and draws nothing.

The DX9 path added:

- shader support
- VBO/IBO support
- more modern texture/device capability handling
- support for higher resolutions and features expected on modern systems

The important architectural point is that the upper scene-building logic in `sith` and `rdroid` remains substantially the same. OpenJones3D modernized the backend under the existing renderer rather than replacing the whole render model.

## Weapon wheel input and slow motion

With a gamepad in the Modern style the draw or holster button (Y by default) has a hold action:
released within 200 ms it acts at the release, while held for 200 ms it opens the twelve-place
weapon wheel and the left stick points at a place. With the keyboard and mouse in the Modern
style, when no action is bound to Q, holding Q for 200 ms opens the same wheel on the weapons and
the mouse points it through a virtual pointer starting at the centre (160 mouse units length 1,
clamped to length 1, Y up positive); releasing Q picks, a shorter tap draws or holsters, and the
mouse look is held while open and for 100 ms after a normal close while keyboard movement keeps
working. The Health key part needs only the Modern keyboard style and the fixed tick: holding the
Health key (any keyboard key bound to `HEALTH`, H by default) for 200 ms opens the wheel on the
healing page, also while climbing and while weapons cannot be used, and a shorter tap heals at
release. While a keyboard-opened wheel is open, the mouse wheel switches between the weapons and
the healing page once per 150 ms and centres the pointer; the right mouse button sets or clears
the marked healing item on the healing page and mutes the mouse target lock while the wheel is
open and until the button is released once. Three openers own a press until their button is
released; the others are ignored meanwhile and only the owner points the wheel. A stick already
pushed at opening does not point until it has returned below 0.5 once or turned more than 20
degrees from its opening direction; until then the weapon in hand stays marked and a release
changes nothing. Releasing picks that place through the same weapon select key as the number
keys; picking the whip on the wheel only selects it, because the quick-whip target check skips a
queued select press while the real key `1` and LB keep their quick whip. The state machine
(`JonesWeaponWheel`) is pure; the game connection reads the live devices from the Babylon input
state once per rendered frame on real time, before the fixed tick, and hands the simulation one
queued key press for that tick.

The pad buttons bound to previous and next weapon (D-pad left and right by default) become two
assigned weapon slots while the wheel's pad part is active. While the wheel is open a press edge
assigns the marked found place's weapon to that slot (moving it from the other slot, freeing it if
already there, or replacing the old weapon) without picking or closing the wheel; a press begun
while open does nothing after closing until released and pressed again. While closed an assigned
slot draws its weapon through the same queued select key as a wheel pick, or puts it away through the
queued weapon toggle when it is already in hand (waiting up to one second in the air; the whip is not
a quick whip), while a free slot or one whose weapon is not owned or not available does nothing; the
pad previous/next keys no longer cycle weapons while active. The slots, their D-pad display, the
"Assign using" hint line and the assigned-place button icons on the ring belong to the pad part
only; with only the keyboard part active they behave as if the wheel were off. A keyboard-opened
wheel instead hides the assign line and, when Q's part is active, draws the Q icon on the place of
the weapon a tap of Q draws (the wheel weapon in hand, else the machete under water, else the last
player weapon the draw key selects); the opener is latched through the closing fade so these icons
do not swap during it. The slots live in `sithWeaponSlots`, are cleared only by a new
game's inventory reset, carry across levels, stay assigned but empty while the weapon is not
owned, and are stored in the save trailer (ADR-0050, `Docs/Formats/NDS-Trailer.md`).
With the wheel switched off, in the Classic keyboard or Classic gamepad style and in Retail the
pad buttons stay previous and next as before.

The same wheel has a healing page
([ADR-0052](../09-decisions/ADR-0052-healing-item-choice.md)), reached by the pad or the Health
key. While a pad-opened wheel is open, D-pad down shows the five healing items and D-pad up returns
to the weapons; the wheel always opens on the weapons. Pointing at an item and releasing the draw
button queues one use request for the next fixed tick, and pressing D-pad down on an item sets it
for the closed wheel's health button, or returns it to Automatic. On a keyboard-opened wheel the
Health key opens the page, the mouse wheel switches pages, the mouse points the items, releasing
the Health key on the page uses the marked item and the right mouse button sets or clears it; the
keyboard clues show the right and middle mouse buttons, and the set item carries the Health key's
icon (on a pad-opened wheel it carries the pad health button's icon). The page, the set choice and
the poison kit rule work with either the pad part or the Health key part, and the choice is stored
in the `HEAL` trailer block.

`gameplay.weaponWheel` turns the wheel on in Enhanced and is locked off in the Retail profile and
QOL-off builds. `gameplay.weaponWheelSlowMotion` is its simulation part: while the wheel is open
the fixed tick's clock is scaled to 0.25 of real time, so the same 20 ms ticks arrive four times
less often. Both default to on in Enhanced, are locked off in Retail, and missing keys are not
written until changed in Options. Classic keyboard, Classic gamepad, Retail and the wheel
switched off keep the original press-time toggle. The wheel's pad part needs the Modern gamepad
style and a connected gamepad; its Q keyboard part needs the Modern keyboard style and no action
bound to Q, and the Health key part needs the Modern keyboard style, neither needing a gamepad.
While a pad-opened wheel is open the left stick does not
move Indy (its X and Y axes are held at zero in `stdControl`); keyboard movement, jumping and the
other buttons still work, and the right stick still turns the camera. If a pad-opened wheel closes
normally with the stick still pushed, movement stays held until the stick has been below 0.3 once
or 400 ms of real time have passed, whichever comes first, without slow motion; a reset, focus
loss, menu, cutscene, disallowed state, or the feature becoming inactive releases it at once. A
keyboard-opened wheel (Q or the Health key) holds the camera look while open and for 100 ms after a
normal close; style change, focus loss, reset or the feature becoming inactive releases it at once.
The wheel does not open while the game's health HUD is hidden, and an open wheel closes without a
pick.

## New inventory row

With the weapon wheel option, the fixed tick, `gameplay.newInventory` and the opening device's
Modern style on, the inventory key opens one horizontal row of carried items instead of the
slow escape-menu screen (`JonesItemRowMenu`, `JonesItemRowWidget`, ADR-0053). The selected item
is centred in a bright frame at 1.25 times the normal cell size and the row slides under it over
120 ms of real time; cells fade at the canvas edges. Counts sit at the lower right of each cell,
blocked items are dimmed and show the game's `JONES_STR_INV_NOUSE` line below the selected
name. A small panel in the bottom right, opposite the game's own health gauge, shows the game's
treasure chest picture, the treasure label with the count and the money in the wheel's palette.
An empty row shows "No items". The bottom hint line shows the last used device's icons for move,
use and close. Choosing a hand-held item Indy already holds in hand (a weapon, the lighter, the
mirror or an Infernal Machine part) puts it away in both the original inventory and the new row
in Enhanced builds; QOL-off builds select it again. When the selected item is in hand, the row's
hint says "Put away" instead of "Use".

The row pauses the game like the original inventory, opens with the same pickup wait, thumbnail,
map hide, pointer release, pause, menu music and close end, and uses the shared item-use
function. The paused picture stays sharp and gets the weapon wheel's backdrop tint scaled by the
row's fade. While the row is active it switches off the engine's paused-game half fade so the
scene is not darkened twice, and the original inventory, pause menu and every other pause keep
it. With Classic controls, the wheel option off, `gameplay.newInventory` off, Retail or
a QOL-off build the original inventory runs unchanged. Options > Gameplay has a **New
inventory** row below the weapon wheel rows, greyed out while the weapon wheel is off or in
Retail.

## Easier climbing

`gameplay.easierMoves` turns on the easier pushing, pulling and air ledge grabs in Enhanced; it is
off in the Retail profile, QOL-off builds and speedrun builds. Pushing and pulling first runs the
original 15 degree cone and facing test; when that misses, the help retries with a 38 degree cone
and the snapped push direction, still requiring the 0.94 facing dot. A falling air ledge grab
first runs the original finder unchanged; when that fails and no weapon is active, the help probes
the middle with a 0.85 facing dot and then 0.02 to the left and right. The ground-below check runs
from the probe base, the square reach checks the same ledge along the negated normal, and a side
probe requires a clear sideways step before moving Indy there and updating his sector. Refusals
leave position, velocity and the three remembered-ledge globals unchanged, except a ground-too-close
refusal remembers the ledge like the original. A ground climb-on turns Indy square to the block and
moves his start position over its first 0.15 s. Options > Gameplay has an **Easier climbing** row,
and a missing key is written only when the option changes.

## Auto-grab ladders and Keep pushing blocks

Two moves that start without a new key press, as in the N64 version. Each has its own option and row in
Options > Gameplay, on by default in Enhanced and off in the Retail profile, QOL-off builds and speedrun builds;
off runs the original code path. The shared rules are in
[ADR-0055](../09-decisions/ADR-0055-moves-that-start-by-themselves.md).

`gameplay.autoGrabLadders` (`sithLadderGrab.c`): on the ground, when the movement input points at a climbable
wall, Indy mounts it through the Jump key's own search and mount. Only a stick pushed at least 95 % of its way
grabs, and it grabs at once; keys need 0.2 s of game time straight into the wall, and releasing, turning away or
losing the wall starts the time over. A stick out of its dead zone counts as the stick in both control styles,
everything else (keys, D-pad, buttons) as keys. A side step, a step back, a quick-step and a locked target that
pulls him elsewhere never grab. After he leaves a wall, he grabs again once the input was released or pointed
away from that wall.

On the wall the directions change from camera-relative to tank-style. So that the input he walked in with doesn't
climb him down again, it climbs up as long as it stays held, whatever its direction on the screen. This ends when
the input is released, turns more than 45 degrees from where it was at the grab, or Indy leaves the wall, and it
isn't saved. A grab with Jump keeps the normal directions.

`gameplay.keepPushing` (`sithPushChain.c`): while Activate and the direction stay held, the next push or pull
starts one or two ticks after the current one. It waits for the block's arrival scripts on the floor, at most
1.4 s, which is how long the left-out "get into position" animation takes, and a block without floor contact
waits 0.05 s to show whether it falls. Push length, speed and script messages are unchanged, and every push
passes the original checks. A refused push ends the chain without a voice line, and so does a push that ends
before its block arrived, because something in Indy's way cut it short. A save between two pushes ends the
chain; a save during a push holds the same state as without the option.

## Faster moves

`gameplay.fasterMoves` (`sithFasterMoves.c`) makes drawing weapons, crouching and moving on a ledge faster and lets
the last two react at once. One option and one row in Options > Gameplay, on by default in Enhanced and off in the
Retail profile, QOL-off builds and speedrun builds; off runs the original code path. The speed is 1.6 times the
original everywhere. The shared rules are in [ADR-0056](../09-decisions/ADR-0056-faster-and-turned-animations.md).

**Weapons and the lighter** (`sithFastMount.c`). The item's script plays the animation and sets the mount time, which
blocks firing, climbing, pushing and the next change, and which the level scripts, the weapon wheel and the item row
wait for. While the weapon update sends the script its select or deselect message, the animation it starts gets
faster and the mount time it sets gets shorter by the same factor. The model in the hand, the sounds and the
lighter's flame come from markers in the animation, so they follow. A change without an animation (after a thrown
grenade) keeps its time, and a `Sleep` inside a pull or put marker (the relics' hum) is shortened like the animation.
The quick whip and enemies aren't touched.

**Ledges** (`sithLedgeStep.c`). Moving sideways and pulling up play faster while Indy runs, with the run or walk
decision of a climbing wall, tick by tick. A sideways step ends as soon as its direction is released or the other one
is pressed: Indy is put on the ledge in front of his hands with the original grab, and his arms blend into the hanging
pose for 0.1 s before the next move can start. The ledge is looked for the way the original step looks for its target.
Without one, or when a grab would move him more than 0.01 (0.1 m), the step goes on. A new step still needs the ledge
0.1 (1 m) further on, so short steps never get him nearer to its end than whole ones.

**Crouching** (`sithCrouchTurn.c`). Another press of the crouch key during the move plays the same animation backward
from the current pose. The move status is turned with it, and the original code that ends the move restores the
collision size, height and move mode from that status. Turning up needs the room above that standing up from the crawl
needs; turning down is refused in shallow water or with a weapon in the hand, like a normal crouch. A key that is held
past the shorter move doesn't undo it.

## Compatibility Philosophy

OpenJones3D generally follows one of these patterns when introducing improvements:

1. Keep the legacy path and add the new one behind a switch.
2. Improve the implementation without changing the public subsystem boundary.
3. Change the default while still allowing the legacy behavior profile.

That is why the project supports:

- the removed DirectX 6.1c and DirectX 9 renderers, and from M6.6 the Babylon renderer
- a legacy-compatible non-`QOL` build profile
- a modernized default profile

without losing the historical structure of the engine itself.
