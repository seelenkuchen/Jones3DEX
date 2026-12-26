# ADR-0052: The healing item choice is picked in the weapon wheel and kept in the save game

- **Status:** Accepted
- **Date:** 2026-12-26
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

1. **The choice is made in the weapon wheel.** While a pad-opened wheel is open, D-pad down steps
   the choice instead of healing: Automatic, then 39 small herbs, 49 small health pack, 38 big
   herbs, 48 big health pack and 46 poison kit, stepping only through items Indy carries and
   returning to Automatic after the last. A line under the slot hint shows the health button and
   the chosen item, dimmed while Indy does not carry it. The pad health binding stays muted until
   the button reads released once, also across a cutscene or focus loss, so a press that began in
   the wheel never heals; the keyboard health key and a keyboard-opened wheel are unchanged.
2. **The choice is stored in the save game ([ADR-0050](ADR-0050-extra-data-at-the-end-of-a-save-game.md)).**
   A `HEAL` block holds the item id (`0` automatic, otherwise one of the five ids). Automatic
   writes no block, so untouched saves stay byte-identical; an old save reads as Automatic; a
   damaged or invalid id becomes Automatic and never fails a load. The choice resets with a new
   game's inventory and carries over between levels, like the wheel's weapon slots.
3. **Automatic is the default and keeps the old order.** A new game, an old save and a missing or
   damaged block use Automatic, which tries 39, 49, 38 and 48 exactly as before. A chosen item is
   used first only while the wheel's pad feature is active and Indy carries it. An item that is
   used up or not available falls back to the automatic order until it is carried again; the
   stored choice is not cleared. Retail and QOL-off builds keep the choice inactive.
4. **The poison kit is used only when chosen and Indy is poisoned.** It is the last step after the
   four health items and is never part of the automatic order because its script uses it up even
   when Indy is not poisoned. While it is chosen and carried, pressing D-pad down while Indy is
   not poisoned does nothing and does not fall through to another item, so the kit is not wasted.
5. **The pad feature owns the choice.** The choice only counts while the weapon wheel's pad part
   is active (Modern gamepad style, a connected gamepad, the fixed tick and Weapon wheel on),
   matching the two assigned slots of [ADR-0051](ADR-0051-weapon-wheel.md).

## Alternatives considered

- **A separate cycle key or an Options row:** leaves no place to see or pick the item while
  playing and adds another binding; the wheel already slows the game for pad choices and has the
  slot hint's space for the health line.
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
- An item that is used up makes D-pad down use the automatic order, and the wheel's health line
  dims the chosen item until Indy carries it again.
- While the pad wheel is open, D-pad down changes the choice and does not heal; a press still held
  when the wheel closes heals only after it is released and pressed again.
