# ADR-0048: No performance level

- **Status:** Accepted
- **Date:** 2026-12-25
- **Relates to:** [ADR-0003](ADR-0003-fidelity-split.md),
  [ADR-0028](ADR-0028-modern-menu-style-and-always-on-gamepad.md)

## Context

The original game had a performance level of 0, 2 or 4, meant for the slow PCs of 1999 and chosen in the
Display dialog (`graphics.performanceLevel`). It changed the simulation, not just presentation. Below 4 it
removed level objects: 13 at the river (9 trees, 4 splashes), 11 in Palawan Temple, 43 plants in Olmec Valley and
9 in King Sol's Mines. It switched off all of the river's snow, left two river soldiers switched off at level 0,
replaced King Sol's Mines windows with unbreakable ones, muted one hit sound and used a smaller intro movie.
The menus already dropped the Performance option in ADR-0028, while keeping the stored value working.

## Decision

The performance level goes away. The game always behaves as at level 4, the retail default:

- Scripts, level objects and new saves see 4. `sithGetPerformanceLevel()` returns the constant
  `SITH_PERFORMANCELEVEL_MAX` (4); there is no setting and no state field.
- The `perflevel` field stays in the save file format, so the header layout and file version do not change.
  Restore ignores its value, and a new save writes 4. A value in an old `Jones.cfg` is ignored and the key is
  no longer written or registered.
- The hit sound always plays and the intro movie always uses the full-size branch.
- The Display screen has no Performance row, and nothing writes `graphics.performanceLevel` any more.
- The level-object checks in `sithThing.c`, the `perflevel` thing argument, the COG function
  `getperformancelevel` and the test seam stay.

## Alternatives considered

- **Keep the setting for old hardware:** the performance level changes what the simulation contains and it
  was already hidden from the menus. The only loss is a way to thin out objects on a very slow PC.
- **Remove the savegame field:** the on-disk format may not change without a format decision, and old saves
  must still load.

## Consequences

- Behaviour at retail's default 4 is unchanged.
- A save made at a low level loads, and scripts see 4 from then on, but objects removed before the save stay
  missing until the level is restarted.
- The only loss is a way to thin out objects on a very slow PC.
