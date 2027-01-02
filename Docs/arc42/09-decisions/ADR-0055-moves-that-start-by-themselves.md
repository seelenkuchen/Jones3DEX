# ADR-0055: Moves that start by themselves repeat the key press's own checks

- **Status:** Accepted
- **Date:** 2027-01-02
- **Relates to:** [ADR-0029](ADR-0029-modern-controls.md), [ADR-0039](ADR-0039-fixed-tick-interpolated-rendering.md), [ADR-0050](ADR-0050-extra-data-at-the-end-of-a-save-game.md)

## Context

In the original, Indy grabs a ladder only on a Jump press, and lets go of a block after every push. The N64
version lets him grab ladders by himself and keep pushing while the buttons are held. Issue #67 asks for both. Such a
move starts without a new key press, so it can surprise the player, skip a level script or reach a place the
original never allowed.

## Decision

1. **The same path as the key.** An automatic move calls the search, the checks and the action of the key press
   it stands for. It never accepts a place, distance or direction that the key would refuse.
2. **Held input is the request.** The move starts only while the input clearly asks for it: a fully pushed stick
   at once, keys after a short time in game time. Another move's key (Jump, Activate, Crouch) wins.
3. **Silent when it can't.** Without a new press there is no "I can't" line and no animation for a failed try.
4. **One refusal or exit ends it until the input is released.** Indy doesn't grab again right after he left a
   wall, and doesn't take a block again before Activate was released.
5. **The held input keeps its meaning.** When a move changes what the directions do, the input that started it
   keeps what it asked for until it is released or clearly turned. Indy walked into the ladder, so the same held
   input climbs up, even when it is the down key or a stick pushed sideways. A new press means what it always did.
6. **Level scripts first.** The next push is decided after the last one's physics and script messages have run.
   A script that locks or moves the block, starts a cutscene, takes the controls or ends the level ends the
   chain.
7. **Own option, off means original.** Each automatic move has its own row, is on by default in Enhanced and
   locked off in the Retail profile, QOL-off builds and speedrun builds. Off runs the original code path.
8. **Not in the save game.** The bookkeeping is reset on load, level change, teleport and death. Saving between
   two pushes ends the chain, so a save never holds a state the original doesn't know.

## Alternatives considered

- **Shorter "get into position" animation instead of none:** rejected; Indy already stands at the block, and the
  stop after every push stays.
- **One option for both moves:** rejected; they are independent, and a player may want only one.
- **Grabbing as soon as Indy touches the wall with keys:** rejected; a key has no "fully pushed", so walking past
  a ladder would grab it.

## Consequences

- Push length, speed and the messages a script gets per push stay as they were; only the pause is gone.
- While keys move Indy forward on the ground, one extra read-only search for a wall runs per tick.
- A new automatic move follows the same eight points.
