# ADR-0052: The healing item choice is picked on a healing page of the weapon wheel and kept in the save game

- **Status:** Accepted
- **Date:** 2026-12-27
- **Relates to:** [ADR-0050](ADR-0050-extra-data-at-the-end-of-a-save-game.md),
  [ADR-0051](ADR-0051-weapon-wheel.md)

## Context

The health button uses the best health item in a fixed order: 39 small herbs, 49 small health pack,
38 big herbs and 48 big health pack, as the original HEALTH function does. The owner wants to pick
which healing item the button uses, without opening the inventory, from the device that already
has a choice wheel for weapons, and wants that choice to belong to the save game. Automatic must
keep the old order and behavior, the poison kit must not be spent by accident, and Retail, QOL-off
builds and old saves must be unchanged.

## Decision

1. **The choice is made on a healing page of the weapon wheel.** A pad-opened wheel always
   opens on the weapons. D-pad down (the health binding) shows the healing page and D-pad up
   (the lighter binding) returns to the weapons. The page has five places in the order 39 small
   herbs, 49 small health pack, 38 big herbs, 48 big health pack and 46 poison kit, each with
   its count. Items Indy does not have, items that are temporarily unavailable, and the poison
   kit while he is not poisoned, are dimmed and cannot be used. Pointing at a place and
   releasing the draw button uses that item on the next simulation tick; a release with nothing
   marked uses nothing. Pointing at a carried item and pressing D-pad down sets it as the choice
   the closed wheel's D-pad down uses, and pressing D-pad down on the item already set returns
   to Automatic (also when it is used up). After a set, releasing the draw button uses nothing
   until the mark moves to another item. The set item carries the health button's icon. D-pad
   left and right assign no weapon slot while the page is shown. A use from the page is one
   request (`sithHealthChoice_RequestUse`), consumed once on the next simulation tick, where it
   sends the same item's `USER0` cog message as the health key and owns that tick's health
   action, so a held health key cannot heal twice; an unusable or refused request is dropped.
   The pad health and lighter bindings stay muted while a pad-opened wheel is open (on both
   pages) and until each button reads released once, also across a cutscene or focus loss, so a
   press that began in the wheel never heals or toggles the lighter; the keyboard health key and
   a keyboard-opened wheel are unchanged.
2. **The choice is stored in the save game ([ADR-0050](ADR-0050-extra-data-at-the-end-of-a-save-game.md)).**
   A `HEAL` block holds the item id (`0` automatic, otherwise one of the five ids). Automatic
   writes no block, so untouched saves stay byte-identical; an old save reads as Automatic; a
   damaged or invalid id becomes Automatic and never fails a load. The choice resets with a new
   game's inventory and carries over between levels, like the wheel's weapon slots.
3. **Automatic is the default and keeps the old order.** A new game, an old save and a missing or
   damaged block use Automatic, which tries 39, 49, 38 and 48 exactly as before. A chosen item is
   used first only while the wheel's pad feature is active and Indy carries it and can use it. An
   item that is used up or not available falls back to the automatic order until it is carried
   again; the stored choice is not cleared. Retail and QOL-off builds keep the choice inactive.
4. **The poison kit is used only when chosen and Indy is poisoned.** It is the last place on the
   healing page after the four health items and is never part of the automatic order because its
   script uses it up even when Indy is not poisoned. On the healing page it is dimmed and cannot
   be used while Indy is not poisoned. With the wheel closed, while it is chosen and carried,
   pressing D-pad down while Indy is not poisoned does nothing and does not fall through to
   another item, so the kit is not wasted.
5. **The pad feature owns the choice and the page.** The choice and the healing page only count
   while the weapon wheel's pad part is active (Modern gamepad style, a connected gamepad, the
   fixed tick and Weapon wheel on), matching the two assigned slots of
   [ADR-0051](ADR-0051-weapon-wheel.md).

## Alternatives considered

- **A separate cycle key or an Options row:** leaves no place to see or pick the item while
  playing and adds another binding; the wheel already slows the game for pad choices and has
  room for a second page.
- **Stepping through the items with D-pad down in the wheel:** the player cannot see what Indy
  has before stepping, cannot go back a step, and cannot use an item from the wheel; the healing
  page shows all five items with their counts at once and can both set and use one.
- **A separate wheel on holding D-pad down:** adds a second hold gesture and delays the instant
  quick heal when the wheel is closed; the existing wheel and its D-pad button already give the
  page a place.
- **Keeping the choice in `Jones.cfg`:** would not belong to a save, would carry across saves and
  a new game, and two saves could not hold different choices (the same reason ADR-0050 rejects it).
- **Putting the poison kit in the automatic order:** its script uses it up even when Indy is not
  poisoned, so an automatic press could waste it; keeping it an explicit choice avoids that.
- **Clearing the choice to Automatic when an item runs out:** would forget the player's pick after
  a temporary shortage; falling back to the automatic order keeps the choice for when the item is
  carried again.
- **A different automatic order:** would change the original HEALTH behavior that old saves and
  Retail expect; Automatic keeps the original order.

## Consequences

- Old saves and saves with Automatic have no trailer bytes for the choice; a save with a chosen
  item gains a 9-byte `HEAL` block, plus the 8-byte trailer header when no weapon slot is assigned.
- A damaged trailer can lose the choice (it reads as Automatic) but never the save.
- An item that is used up makes D-pad down use the automatic order, and the healing page dims the
  item until Indy carries it again.
- While the pad wheel is open, D-pad down shows the healing page or changes the choice and does
  not heal; releasing the draw button on the page uses the pointed item (even as the wheel
  closes), and a press still held when the wheel closes heals only after it is released and
  pressed again.
- A use from the page reaches the simulation as one request on the next tick, so it cannot
  repeat.

## Amendment (2026-12-30): the keyboard Health key and mouse reach the page (owner, issue #63)

The healing page, the choice and the poison kit rule are no longer pad-only. They also work through
the wheel's Health key part (the setting on, the Modern keyboard style and the fixed tick): holding
the Health key for 200 ms opens the wheel on the healing page, a short tap heals at release, the
mouse wheel switches between the pages with a 150 ms lock, the mouse points the places, releasing
the Health key on the page uses the marked item, and the right mouse button sets or clears the marked
item (also after Q opened the wheel on the weapons and the mouse wheel switched to the page).
Releasing Q on the healing page uses the marked item by the same release rule.

The set item carries the Health key's icon on a keyboard-opened wheel and the pad health icon on a
pad-opened one; a keyboard-opened wheel whose `HEALTH` action is unbound on the keyboard shows no
badge, and Automatic shows none either way. The keyboard hint lines show the right and middle mouse
buttons instead of the pad health and lighter buttons. The opener is latched through the closing
fade so the badge and hint icons do not swap during it.

Decision 5 is superseded: the choice and the healing page count while either the wheel's pad part or
its Health key part is active. The pad part, its bindings and its pick rules are unchanged, and
Retail and QOL-off builds still keep the choice and the page inactive.
