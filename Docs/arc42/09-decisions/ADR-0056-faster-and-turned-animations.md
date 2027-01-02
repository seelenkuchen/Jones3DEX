# ADR-0056: A faster or turned animation takes everything timed with it along

- **Status:** Accepted
- **Date:** 2027-01-02
- **Relates to:** [ADR-0039](ADR-0039-fixed-tick-interpolated-rendering.md), [ADR-0050](ADR-0050-extra-data-at-the-end-of-a-save-game.md), [ADR-0055](ADR-0055-moves-that-start-by-themselves.md)

## Context

Issue #66 asks for faster weapon changes, crouching and ledge moves, for a crouch that can be turned around halfway and
for a ledge step that stops when the direction is released. In the original these moves are animations that always
play to the end. Their markers fire the sounds and show the weapon, level scripts and the item scripts set waits of the
same length beside them, and the code that ends a move decides what state Indy is in. Changing only the animation would
let a weapon fire before it is in the hand, or leave Indy with the wrong collision size.

## Decision

1. **Speed is the track's playback speed.** The animation data, its markers and its frame rate stay as they are, so
   everything a marker does follows by itself.
2. **A wait that stands for an animation is shortened by the same factor, where it is set.** Scripts aren't edited. The
   engine knows that an item script is handling a weapon change, and only changes what it starts and sets then. A wait
   without an animation keeps its time.
3. **Turning around is the same animation played backward.** A playback speed below zero rewinds a track, sends no
   markers and ends it at its first frame. No other animation is started, so the pose never jumps.
4. **The original code ends every move.** A turned or stopped move only changes the move status or the place first; the
   size, height, attachment and move mode are restored by the code that ends the original move.
5. **A stop needs a place the original accepts.** Indy stops on a ledge only where a grab would put him in the same
   place. Otherwise the move goes on.
6. **A save holds nothing new.** A turned move is recognised by its animation and its move status not matching, both of
   which are saved; a stop that is still blending is ended before the save is written.

## Alternatives considered

- **Blending from the running animation into the opposite one:** rejected; the two differ in length and pose, and the
  height of the root would jump or need its own correction.
- **Starting the opposite animation at the matching frame:** rejected for the same reason, and its markers would play
  the sounds again.
- **Overriding the waits in replaced scripts:** rejected; it would copy game data, and mods with their own weapon
  scripts would not get faster.
- **Stopping a ledge step at the next hand grip:** rejected; the issue asks for a stop where Indy is.

## Consequences

- A weapon script of a mod gets faster too, if it plays its animation and sets its mount time in the same message, as
  all original ones do.
- A version from before this decision that loads a save made during a turned crouch plays that move forward; it
  ends in the right state, with a jump in the pose.
- A new faster move uses the playback speed and looks for the waits around it first.
