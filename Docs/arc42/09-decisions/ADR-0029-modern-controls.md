# ADR-0029: Modern controls as an Enhanced option

- **Status:** Accepted
- **Date:** 2026-11-08

## Context

Retail uses tank controls on PC (turn and run, a "Look" button, sidesteps) and the N64 port added a slow
strafe. Both are awkward on a current gamepad. The hard part is to combine fluid, omnidirectional running with
the precision that block pushing and platforming need. These changes reach the simulation (movement, camera,
targeting, inventory use), so under the fidelity rules they are Enhanced options that the Retail profile
turns off. Decided in the owner's design session on 2026-11-08.

## Decision

A **Keyboard & mouse style** and a **Gamepad style** option, each with the values Modern and
Classic. The owner's play-test on 2026-11-15 found the keyboard tank-like and the gamepad
twin-stick, and chose exactly that as the default: the keyboard and mouse default to Classic and
the gamepad to Modern (until 2026-12-26, see the amendment). Classic keeps the camera following Indy and, on
the keyboard, the classic mouse bindings; the true original tank movement remains only in the
Retail profile. The Retail profile forces both to Classic, and the retail trace stays identical.

Modern, on a gamepad:

| Input | Action |
|---|---|
| Left stick | Camera-relative, omnidirectional movement; a small push walks, a full push runs |
| Right stick | Free camera (replaces the "Look" button) |
| R3 | Snap the camera behind Indy |
| L3 | Toggle crouch or crawl |
| LB / RB | Quick-step: hold RB and push a direction to step left, right, forward or back, independent of the stick magnitude |
| LT (hold) | Target lock on the visible hostile closest to the free camera's forward direction within 35 degrees; with no target it centers the camera forward. While held, the left stick sidesteps sideways and walks or backpedals forward and back. Release ends the lock |
| RT | Fire the weapon, whip or punch |
| A | Jump, swim up |
| X | Context action: grab, pull, push, open |
| B | Roll or dodge |
| Y | Holster or draw the weapon |
| D-pad Up | Toggle the lighter |
| D-pad Down | Use the best health item carried |
| D-pad Left / Right | Previous / next weapon, or two assignable weapon slots with the weapon wheel (ADR-0051) |
| View | Open the full inventory |
| Menu | Pause |

Keyboard and mouse get the same model: WASD moves relative to the camera, the mouse drives the free camera,
and quick-step, target lock and quick-select have keys.

The free camera keeps the game's camera collision. Any camera set by a COG script or a cutscene, including
fixed puzzle views, overrides the free camera while it is active.

## Consequences

- A separate milestone before M8, with its own design and tests; it reworks parts of the movement, camera
  and inventory logic in `sith` and `Jones3D`, each change marked `// Added:` or `// Altered:`.
- Quick-step left and right reuse the original sidestep, so alignment for block pushing and jumps
  matches retail. Forward and back use the same distance and time so the four steps stay consistent.
- New tests need recorded inputs with expected Enhanced traces; the Retail traces must not change.
- Speedrun and savegame behavior under Classic is unchanged; under Modern, movement differs by design.

## Implementation (2026-11-13)

The styles are read once at startup into `sithControl`, where `engine.input.keyboardControlStyle` and
`engine.input.gamepadControlStyle` select Modern or Classic per device; non-QOL builds always stay
Classic. The amendment below replaces the original single `engine.input.controlStyle`, which is now
read only for migration. The movement layer never edits the original movement code. It
runs once per frame before `sithPlayerControls_Process` reads its functions and writes virtual key
overrides: `FORWARD` and `BACK` carry the translated direction and amount, `TURNLEFT` and `TURNRIGHT`
keep their meaning only in the relative states, `RUNFWD` carries walk/run, and quick-step suppresses a
held `STPLEFT`/`STPRIGHT` so only the press edge reaches the original sidestep force move. In the
camera-relative states the layer instead turns `orient` directly toward the move heading, about
the world up axis at up to 1080 degrees per second with the last few degrees eased. From standing,
or for a change over 100 degrees (including reversing), the facing snaps in one update. The
stand-to-walk/run and walk/run-to-stand transitions are skipped, reaching their walk or run move
mode and animation in the same update, so a push from standing moves Indy at once. The original
turn keys stay off. `sithControl_ClearKeyOverrides` drops the overrides before every player frame,
so a cutscene or a transition cannot inherit them.

One move-status classifier (`sithModernControls_GetMode`) is shared by movement and the free camera. It
returns the original tank-style states (climbing, pushing, vehicles, slides) as relative, leaves jump and
forced-move states to the real keys, makes surface swimming and every other grounded state camera-relative,
and makes underwater swimming camera-relative in 3D. The
free camera is world-anchored: its yaw and pitch live in the camera module rather than in Indy's
orientation, right-stick and mouse input orbit it, and the original camera collision is kept. A camera set
by a COG script or a cutscene overrides it for the duration.

Target lock is acquired on the press edge of `TARGETLOCK` from living hostiles, within
35 degrees of the free camera's forward direction and inside the track range, that are visible
from the camera's eye position rather than from Indy; the smallest angle to the camera direction
wins, with distance as the tie-break. The held lock's visibility check uses the same camera eye,
while the range stays measured from Indy. While held, Indy turns toward the target with the
same direct rotation. A sideways stick holds the original sidestep keys, so the original animation
and distance repeat and quick-step's press-edge rule stays off; forward and back walk and
backpedal. The locked step's force move plays at twice its animation rate, which also halves its
duration and doubles its velocity, keeping the distance per step; the held key starts the next
step as soon as the previous one ends. Without a target the camera is centered forward for the
press and the stick uses Indy's facing. The gamepad binder redirects a scheme's left-trigger Run
binding to target lock in Modern, while Classic keeps it as Run.

The first owner play-test replaced the slow turn-in-place with the direct facing rotation and the
continuous strafe thrust with the original repeated sidesteps. The second replaced the remaining
turn-and-pause when starting or reversing with the snap and transition skip above, doubled the
locked sidestep rate, and moved the lock's line of sight to the camera. The third turns the
horizontal momentum with the facing and shortens the start to the original walk or run speed in
about 0.15 s, both only on Modern ground moves; release still stops at once. Deferred: favourite
weapons for D-pad left/right: the weapon wheel's two assignable slots later replace this plan
([ADR-0051](ADR-0051-weapon-wheel.md)); with the wheel off they remain previous and next owned
weapon. The fourth steers underwater swimming through the free camera's yaw and pitch: the stick's
direction becomes a 3D target, the facing turns toward it at 360 degrees per second in yaw and 180 in
pitch (eased near the target, pitch limited to the original 75 degrees), and the original swim thrust
runs from an override of its JUMP key. On the surface the original camera-relative thrust and ledge
grab stay as they were. The fifth makes quick-step a held modifier, RB or Left Alt, plus a
direction: the camera-relative push is resolved to the nearest of Indy's four directions and takes
one step. The sixth gives forward and back one shared timed step: it covers 0.1 ground units in the
sidestep animation's measured time (frames / fps; half that time while
locked, like the locked sidesteps) through the normal ground movement, so the walking collision and
ledge checks stop it at walls and edges, and the puppet-controlled walk or walk-back animation
matches the feet to the actual velocity. It holds the walking status with the controls disabled
until it ends, then returns to standing; there is no teleport and no hop. Left and right stay the
original sidestep force moves, and travel about 0.047 units free in the running game (measured
2026-12-27). While target-locked, a held backward stick is a continuous backpedal
at the locked sidestep ground speed, with the walk-back animation and Indy facing the target; release
stops it at once. The M7.7k locked hop-back path is removed. The step is not saved: a save
ends a running step first, so a loaded player is never left with its controls disabled.

## Amendment (2026-11-15): per-device styles

The owner play-tested the single Modern style and found the keyboard behaved like the original
tank controls while the gamepad was twin-stick, and chose that as the default. The two behaviours
came from the device paths, not from the move translation alone:

- `sithModernControls_Update` already read the keyboard `FORWARD`, `BACK`, `TURNLEFT` and
  `TURNRIGHT` keys as a move vector, so the keyboard did reach the camera-relative movement.
- The free camera only orbited from the right stick and from the `MOUSETURN`/`PITCH` axes. In
  normal play `sithControl_RegisterMouseBindings` bound the mouse to the classic
  `TURNLEFT`/`TURNRIGHT`/`FORWARD`/`BACK` functions instead of `MOUSETURN`/`PITCH`, so the mouse
  could not orbit the free camera at all, and the Modern keyboard scheme bound A and D to the
  sidestep functions (`LEFT`/`RIGHT`) that the translation did not read. Without a camera it could
  orbit, the keyboard's camera-relative move kept collapsing back onto the original follow camera,
  which reads as tank controls. The gamepad was unaffected because its right stick orbits the
  camera.

The styles are now separate, per device, and they select the camera and mouse extras. The Enhanced
movement translator itself runs in every QOL build, whatever the two styles say; only the Retail
profile (a non-QOL build) keeps the true original tank movement. The owner's decision on review was
that "Keyboard & mouse style: Classic" must be exactly the keyboard behaviour before the option
existed:

- `engine.input.keyboardControlStyle`, Classic by default (until 2026-12-26, see the amendment):
  the same `FORWARD`, `BACK`, `TURNLEFT`
  and `TURNRIGHT` keys feed the camera-relative translator as before, the camera follows Indy, and
  the mouse keeps the classic `TURNLEFT`/`TURNRIGHT`/`FORWARD`/`BACK` bindings, so it does not orbit
  the free camera. The A/D sidestep bindings are not part of the translation.
- Keyboard Modern: the same translator plus the A/D sidestep bindings as lateral movement and the
  mouse X/Y axes bound to `MOUSETURN`/`PITCH`, so the mouse turns the free camera.
- `engine.input.gamepadControlStyle`, Modern by default: the left stick drives the camera-relative
  movement and the right stick the free camera. Classic keeps the left-stick translator with the
  original follow camera and the classic LT/RB bindings.
- `sithControl_IsModernControlStyle()` means "either device is Modern" and gates the shared free
  camera, Look-to-snap and the new-install default scheme. `sithControl_IsModernMovementEnabled()`
  is the translator: always true in QOL builds, false in the Retail profile/non-QOL build.
- The old `engine.input.controlStyle` is read once for migration only: `classic` sets both styles to
  Classic, `modern` or a missing key gives the defaults (until 2026-12-26, see the amendment).
  Startup writes the new keys only on a new
  install or after Options has already written one; an existing config with only the old key is
  left alone until the player changes the style in Options.
- The rows moved from Options > Gameplay to Options > Controls, next to Mouse camera, and are
  locked in the Retail profile and non-QOL builds.

With the default styles the headless traces are byte-identical to the build before the option: the
keyboard still takes the pre-option translator path, and the gamepad Modern style is that build's
behaviour. The Retail profile keeps the true tank movement and the same trace.

## Amendment (2026-11-21): quick whip on the Modern step-left row

The Modern gamepad's step-left row now carries quick whip instead of a reserved LB. The binder maps
that row's gamepad control (LB) to `SITHCONTROL_QUICKWHIP`, and the Button Layout's Controller screen
names the row **Quick whip**; the keyboard screen and the Classic style keep **Step Left**. RB's
quick-step modifier and the Classic held sidesteps are unchanged, and the `.kfg` format keeps its 37
actions. See [ADR-0038](ADR-0038-quick-whip.md).

## Amendment (2026-11-29): climbing down

The camera-relative movement overrides `BACK` from standing: it turns Indy toward the camera and
walks him instead of reaching the original climb-down check. From standing on the ground, away
from a target lock and a swim, the Modern layer now runs the unchanged
`sithPlayerActions_CheckClimbDownWall` in three gestures:

- **Behind:** the requested heading is more than 135 degrees from Indy's facing, so this is the
  original back-to-the-drop semantics with the matched climb-down call.
- **Back quick-step:** a quick-step resolved backward runs the same check before it starts the
  timed step, so an edge wins over the step.
- **Into the drop:** a push within 45 degrees of Indy's facing that is held for 0.25 s while the
  edge has stopped him turns Indy 180 degrees about the world up axis, checks, and restores his
  exact facing if there is no edge. A failed check waits for the push to be released.

Running toward the drop within the same 45 degree cone is checked every frame without the hold. On a
hit the last stretch begins: he keeps running, so the original run handler still sees a jump and
leaps, and each frame the layer predicts the edge check one frame ahead at his run speed. When that
prediction leaves the short hang band he stops at the last moment before running off, turns 180
degrees and climbs down. The running jump itself is unchanged.

The check keeps its weapon guard, and the Retail profile never runs this layer, so its trace is
unchanged.

## Amendment (2026-12-26): Modern keyboard and mouse is the new-install default

The owner changed the new-install default of **Keyboard & mouse style** from Classic to Modern.
The scheme "Modern keyboard and gamepad" (built-in index 4, the one a new install gets) now starts
with Modern keyboard and mouse as well as Modern gamepad. New players had a **Mouse camera: On**
row while the Classic keyboard style kept the old turn-and-walk mouse bindings, so their mouse did
nothing. The default now matches the Modern scheme it chooses.

- New installs, with neither `engine.input.keyboardControlStyle` nor the old
  `engine.input.controlStyle`, default to Modern keyboard and mouse and Modern gamepad and write
  `engine.input.keyboardControlStyle = modern`. The static default in `sithControl` matches
  (`J3D_QOL_VALUE(true, false)`).
- A stored `engine.input.keyboardControlStyle` always wins; `classic` stays Classic. An unknown
  value logs and falls back to the new default, Modern.
- Existing players with only the old `engine.input.controlStyle` keep what they had: `classic`
  sets both devices to Classic; `modern` or an unknown value gives Classic keyboard and Modern
  gamepad. Startup still does not rewrite that key.
- In Options > Controls, picking the built-in Modern scheme moves the **Keyboard & mouse style**
  row to Modern at once, so the player can change it back before Apply. Resetting that scheme sets
  both style rows to Modern. Changing to another scheme or opening the tab with it already selected
  leaves the style rows alone, and values are stored only on Apply.
- The Retail profile and non-QOL builds stay Classic and write nothing.

## Amendment (2026-12-27): the scheme picker hides the 1999 presets

The Controls **Scheme** row now lists **Modern keyboard and gamepad**, **Classic keyboard and
gamepad**, an original 1999 preset (indices 0 to 2) only when that preset was the selected scheme
when the screen opened, and then the custom schemes in list order. Players do not know the three
1999 presets, and the first already has the same keyboard keys as the Classic scheme; keeping the
opened preset visible lets a player who uses one keep it. The scheme list, its indices and the
stored names do not change: the Classic scheme's stored name remains `Keyboard and gamepad`.

## Amendment (2026-12-27): running is the default on the Modern keyboard

On the Modern keyboard style running is now the default and Left Shift is a slow walk. The Default
to Run option has two settings, one per keyboard style, and each style reads and writes only its
own key: the Modern keyboard style uses `gameplay.modernDefaultRun`, on when missing, and the
Classic keyboard style, the Retail profile and QOL-off builds use the original
`gameplay.defaultRun`, off when missing, exactly as older versions stored it. There is no
migration between them. Startup applies the active style's setting. Options > Gameplay has one
Default to Run row for the active keyboard style; it shows that style's setting and writes only
its key, only when the player changes the row. Switching the keyboard style applies the other
style's setting to the run bit at once, and a stale Gameplay row loaded for the old style never
writes its value to the new style's key. While the Modern movement
translator writes the movement keys, the run bit no longer changes its walk or run decision: it
overrides `ACT1` so a small stick push walks and the keys follow the translator, while swimming
boosts and vehicles keep the real key.

With the keys resolving to walking, a grounded camera-relative Modern keyboard move without target
lock, quick-step, swim or crawl changes two directions: sideways-only input faces the camera and
holds the original sidestep at its normal rate, and backward input (S, S+A or S+D) faces the camera
and walks backwards continuously with the walk-back animation at the walk speed, like the locked
backpedal. Forward input, including W+A and W+D, keeps the camera-relative walk. The back walk stops
at once on release and changes at once when Shift is released or another direction is pressed. The
step rule also applies with the option off and Shift not held, where the keys normally walk. Classic
keyboard, the Retail profile and QOL-off builds keep their old movement except for the stored option
at startup. The Options > Gameplay help now says that Shift walks, in English and German.

## Amendment (2026-12-27): held quick-step, slow-walk tap and locked walking sidestep

The target lock's sideways step also works with the walking movement keys at their 0.5
magnitude; a stick still needs more than 0.5, so the gamepad is unchanged.

The held quick-step modifier repeats. Once the direction and modifier have been held past 0.4 s
since the push began, it keeps stepping, one whole step after the other, with the next step
starting when the previous one ends, in the direction held now, through the same distance, rate,
ledge, wall and climb-down rules, until the direction or the modifier is released. A short tap
still takes one step, a running step always finishes, and a refused or blocked step is not retried
every frame. Pause, menus,
cutscenes and jump states end the repeat while keeping the latch for a held push; a save
or level change clears it. The hold timing and latch live in the pure `sithModernStepHold` module,
and the tracked step and held-step state in `sithModernHeldStep`.

In the Left Shift slow walk, a W or S tap from standing takes one shared timed step: forward turns
to the pushed direction first, backward faces the camera first. The timed step covers 0.1 units;
the original sidestep covers about 0.047 units in the running game. Held past 0.4 s the running tap
step ends and the slow walk or the backward walk takes over in the same frame, without a stand
frame or stopped velocity, keeping the walk animation running. Shift released during the step lets
it finish. An already walking or running Indy pressing Shift goes straight into the walk without a
step. A and D keep the original sidestep, so a tap is one step.
