# ADR-0051: The weapon wheel sends the same key presses as the number keys

- **Status:** Accepted
- **Date:** 2026-12-25
- **Relates to:** [ADR-0003](ADR-0003-fidelity-split.md), [ADR-0029](ADR-0029-modern-controls.md),
  [ADR-0030](ADR-0030-fixed-50hz-physics.md), [ADR-0050](ADR-0050-extra-data-at-the-end-of-a-save-game.md)

## Context

The owner wants weapons picked by holding a button instead of pressing a number key. The wheel opens over
the game, slows it while open and picks the weapon under the pointer when released. The simulation,
savegames and the Retail profile must not change. Ownership, availability and the buffering of a select
press belong to the game's weapon code, not to an overlay.

## Decision

1. **A pick becomes one queued press of the weapon's own select key,** so ownership, ammunition and
   buffering rules stay the game's. Releasing the wheel on an owned, available weapon queues the key the
   number keys use for it (`sithControl_QueueKeyPress`); a quick tap of the draw button or Q queues
   the draw/holster key. When weapons cannot be used, such as in the air, the queued press waits up
   to one second of game time and a newer pick replaces it.
2. **Tap or hold on the draw button is told apart on real time, once per rendered frame before the fixed
   tick.** A release within 200 ms is a tap; holding 200 ms opens the wheel and releasing then picks. Real
   time per rendered frame keeps the threshold the same at any frame rate and while the game is slowed.
3. **Slow motion scales the fixed tick's clock, so every tick is unchanged and only fewer happen per
   second.** `gameplay.weaponWheelSlowMotion` asks the fixed tick for a 0.25 time scale on every rendered
   frame while the wheel is open; the same 20 ms ticks run four times less often.
4. **The left stick points the pad wheel; Q and the mouse point the keyboard wheel in the Modern keyboard
   style.** The owner tried the right stick first and found it needs a claw grip, so the left stick points
   while it holds Indy's movement axes at zero and the right stick keeps turning the camera. When no
   action is bound to Q, holding Q opens the same wheel and the mouse points a virtual pointer from the
   centre (160 mouse units are length 1); the camera look is held while open and for 100 ms after a
   normal close, keyboard movement keeps working and a tap of Q draws or holsters like the pad
   (changed 2026-12-27 on the owner's request). One device owns a press until its button is
   released.
5. **Twelve fixed places, so a weapon is always in the same spot; not owned stays empty.** Clockwise from
   the top: whip, pistol, Tokarev, Mauser, Simonov, submachine gun, shotgun, bazooka, grenade, satchel,
   machete and fists. The list never shifts to hide a weapon.
6. **Weapon pictures are made from the game's own 3D models at run time, nothing is shipped.** The flat
   icons are drawn from the HUD menu item models into the HUD layer and read back as cropped, premultiplied
   images in memory, nothing written to disk. The D-pad display uses the same images as light silhouettes.
7. **D-pad left and right are two assignable slots, saved with the game ([ADR-0050](ADR-0050-extra-data-at-the-end-of-a-save-game.md)).**
   While the wheel's pad part is active (Modern gamepad style, a connected gamepad, the fixed tick and the
   Wheel option on), pressing D-pad left or right on a marked found place assigns its weapon to that slot;
   pressing the button while the wheel is closed draws it through the same queued select key, or puts it
   away when it is already in hand, and a free slot or one whose weapon is not owned or not available does
   nothing. The slots live in the game and travel in the save trailer; the D-pad display shows
   them. Previous and next weapon stay on the keyboard and on the pad when the wheel is off.

Options > Gameplay has **Weapon wheel** (`gameplay.weaponWheel`) and **Weapon wheel slow motion**
(`gameplay.weaponWheelSlowMotion`), both on in Enhanced and locked off in Retail and QOL-off builds. The
D-pad display is its own option, `ui.hud.dpadDisplay` (Off, Fade or Always; Fade by default in Enhanced,
locked Off in Retail and QOL-off builds).

## Alternatives considered

- **Calling the select function directly:** would repeat the select key's ownership and availability
  checks, its change-in-progress behavior and its buffering, and the simulation would no longer take the
  same path as a number key.
- **Live 3D models on the wheel:** would draw twelve models through the 3D scene every frame, need its own
  camera and lighting and tie the overlay to the renderer; flat pictures are enough to recognise a weapon.
- **The slots in `Jones.cfg`:** would not belong to a save, would carry across saves and a new game, and
  two saves could not hold different assignments (the same reason ADR-0050 rejects it).
- **Previous and next on the free slots:** what a button does would depend on what is assigned or owned,
  and the slots would change meaning as they fill; previous and next stay on the keyboard and return on
  the pad when the wheel is off.

## Consequences

- The wheel needs the fixed tick; with it off, the wheel does not open.
- Both options are off in Retail, which keeps the original draw button and D-pad bindings.
- A player who binds an action to Q keeps that binding and has no keyboard wheel; the pad wheel is
  unaffected.
- While the pad part is active, a tap of the draw button acts at release instead of at press, which is
  what makes the hold distinguishable.
- The pad slots, their display, the hint line and the assigned-place icons belong to the pad part only;
  with only the keyboard part active they behave as if the wheel were off.

## Amendment (2026-12-30): the Health key and the mouse in the wheel (owner, issue #63)

The Modern keyboard style gets a second opener and mouse actions beside Q and the pointer. The
Health key (any keyboard key bound to `HEALTH`, H by default) held for 200 ms opens the wheel on the
healing page, also while climbing and while weapons cannot be used; a shorter tap heals at release,
as before. The Health key part needs the wheel setting on, the Modern keyboard style and the fixed
tick, and does not need Q to be unbound. Q still opens the weapon page.

While a keyboard-opened wheel is open, one mouse wheel notch switches between the weapon and healing
pages with a 150 ms lock and centres the virtual pointer; the right mouse button sets or clears the
marked healing item on the healing page. The mouse `TARGETLOCK` binding stays muted while the wheel
is open and until the button is released once. Three openers now own a press (the pad draw button,
Q and the Health key); the opener that begins first owns the wheel until released.

On a keyboard-opened wheel the hint lines use mouse icons (the right button for setting, the middle
button for the page) and the pad's "Assign using" line and assigned-slot icons stay hidden. When Q's
part is active a Q icon marks the place of the weapon a tap of Q draws: the wheel weapon in hand,
otherwise the machete under water, otherwise the last player weapon the draw key would select. On the
healing page the set item carries the Health key's icon on a keyboard-opened wheel and the pad health
icon on a pad-opened one. The opener is latched through the closing fade, so a switch of the live
opener does not swap the icons during it.

The pad part, the draw-button behavior, the Retail profile and QOL-off builds are unchanged. The
consequence that binding an action to Q leaves no keyboard wheel is narrowed: Q then opens nothing,
while the Health key still opens the healing page.
