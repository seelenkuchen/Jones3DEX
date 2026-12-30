# ADR-0053: The new inventory is one fast row beside the original menu

- **Status:** Accepted
- **Date:** 2026-12-30
- **Relates to:** [ADR-0003](ADR-0003-fidelity-split.md),
  [ADR-0029](ADR-0029-modern-controls.md), [ADR-0039](ADR-0039-fixed-tick-interpolated-rendering.md),
  [ADR-0051](ADR-0051-weapon-wheel.md), [ADR-0052](ADR-0052-healing-item-choice.md)

## Context

The original inventory is a slow three-column escape-menu screen. On devices that already have the
weapon wheel, the carried items can be seen at a glance, picked in one movement and used without
waiting for the menu's item animations. The simulation, savegames and Retail profile must stay
unchanged, the original menu must remain for every case where the shortcut is not available, and the
row must follow the wheel's visual language and device hints.

## Decision

1. **One horizontal row replaces the inventory only in Enhanced.** With the weapon wheel option, the
   fixed tick, `gameplay.newInventory` and the opening device's Modern style on, the inventory key opens
   the new row. The original inventory stays for Classic controls, with the weapon wheel off, in Retail
   and in QOL-off builds. The row pauses the game like the escape menu, keeps the original's pickup wait,
   thumbnail, map hide, pointer release, pause, menu music and close end, and uses the same shared
   item-use function as the original menu. A blocked item stays open with the short menu sound.
2. **The row is state, a layout and a HUD widget.** `JonesItemRow` is the pure selection and use state;
   `JonesItemRowGame` fills it and its header (money, treasures found, health) from the player;
   `JonesItemRowLayout` gives the rectangles shared by drawing and pointer hit tests; `JonesItemRowMenu`
   owns the real-time session, input latching, the 120 ms ease-out slide offset and the 150 ms close fade;
   `JonesItemRowWidget` is the HUD widget in the overlay table, drawn after the weapon wheel. The widget
   takes the wheel's palette, frame and outline tints, fonts, name layout and hint helpers, and draws the
   row only through the layout's rectangles, snapped to whole pixels at the window's scale.
3. **Input is direct and latched at opening.** Left/Right or A/D move, the mouse wheel steps, the Modern
   pad's D-pad or left stick moves, Enter, keypad Enter, the Activate key or pad A uses, and the inventory
   key, Escape, the right mouse button or pad B closes; clicking a cell selects it and clicking the
   selected cell uses it. A click while the row slides hits the cell drawn there through the session's
   running slide offset. Everything held at opening or on focus return waits for release once, and input
   is ignored without focus. The selected item's name and count or the game's no-use line are drawn in a
   bright centred frame, and the bottom hint line shows the last used device's icons for move, use and
   close.
4. **The paused frame is captured once.** At opening the game is already paused; the back buffer is read
   once, reduced and blurred on the CPU into a small picture that the widget uploads once and draws
   stretched and darkened behind the row. If the picture cannot be read, only the darkening is drawn.
   The picture and its image are freed on close and whenever the render device changes.
5. **Options and texts are shared.** Options > Gameplay has a **New inventory** row below the weapon
   wheel rows (`gameplay.newInventory`), greyed out while the weapon wheel is off or in Retail. All
   column-written texts of the row and option have English and German (informal "du") entries.

## Alternatives considered

- **Replacing the original inventory everywhere:** would change Classic, Retail and QOL-off behavior and
  make the new presentation a requirement for players who prefer the original menu.
- **Blurring the background every frame:** the game is paused while the row is open, so the same frame
  would be read and blurred again and again for no visible change; capturing it once at opening is
  cheaper and keeps the pause smooth.
- **Drawing with its own geometry or separate pointer math:** would let the bright frame and the hit
  test drift apart, especially during the slide; both use the same layout rectangles and the session's
  slide offset.
- **Adding a new item or save format:** the row uses the original carried items, item-use function and
  header values; it adds no game state and no savegame data.

## Consequences

- The new row is available only with the weapon wheel option, the fixed tick and a Modern device; every
  other combination keeps the original inventory unchanged.
- Retail and QOL-off builds lock the option off and never draw the row or capture a picture.
- The row adds only presentation and input code; the simulation, savegames and the retail trace are
  unchanged.
