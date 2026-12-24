# ADR-0046: The post-processing chain records a frame in two parts

- **Status:** Proposed
- **Date:** 2026-12-24
- **Relates to:** [ADR-0042](ADR-0042-babylon-second-game.md),
  [ADR-0043](ADR-0043-babylon-postfx-module.md)

## Context

`postfx::Chain::record()` (ADR-0043) runs the Hdr effects, the resolve and the Ldr effects in one call and
writes one output. A game needs more than that:

- The frame on screen is written again later, in another command list, into a texture of the game's own: for a
  screenshot, or by a recorder that keeps the last frames. That can happen several times, at sizes other than
  the window's.
- Hdr effects can carry state from frame to frame (temporal history, a smoothed strength). Running them again
  for a screenshot would change the frames that follow it.
- A device without a swapchain still runs the Hdr effects every frame, so that their state is right, but has
  nothing to write until a screenshot asks for it.
- An Ldr effect the player switches between the frame and the screenshot shows its new setting in the
  screenshot.

## Decision

1. **The chain is split at the resolve.** `recordScene()` runs the Hdr effects, once per frame, and keeps their
   result. `recordOutput()` runs the resolve and the Ldr effects from the kept result into one output. It can be
   called any number of times, with any size, in the scene's command list or a later one.
2. **The kept scene is the result and the frame's inputs.** An extra output has the time and frame index of the
   frame it repeats, so film grain matches. Which Resolve and Ldr effects are active is asked at each output.
3. **State from frame to frame belongs in Hdr effects.** Resolve and Ldr effects may run several times for one
   frame, or not at all, so they depend on their settings and the pass context alone.
4. **The result is kept in place, not copied.** The target the last Hdr effect wrote stays out of the pool's
   circulation until the next `recordScene()`, `dropScene()` or `close()`. When no Hdr effect ran, the result is
   the caller's own color texture, which the caller keeps alive; `dropScene()` is for a caller about to destroy
   it.
5. **`endFrame()` is a call of its own,** once per presented frame. The scratch targets of an output go back to
   the pool when that output is recorded and still count as used in the frame. Extra outputs therefore share
   targets with the frame's own, never take one away from the next frame, and are freed after they stop.
6. **`record()` stays** as the three calls in one and records the same commands as before.

## Alternatives considered

- **Running everything again for an extra output:** no new interface, but Hdr effects with state advance twice
  for one frame, so a screenshot changes the frames after it, and the expensive half of the chain runs twice.
- **The caller keeps its own copy of the frame:** a copy of the finished output has the window's size and the
  old Ldr settings, and costs a copy every frame in case a screenshot follows. A copy of the scene before the
  resolve needs the caller to know the chain's targets, and to run the resolve and the Ldr effects itself.
- **A "skip the Hdr effects" flag on `record()`:** one call with two meanings; what it reads and how long that
  stays valid would be hidden in the flag, and a frame without an output still has no call.

## Consequences

- One scene-sized target stays allocated between frames. The pool kept it before too, so memory use does not
  grow; it only can't be scratch space for the outputs that follow the frame.
- A caller of `recordScene()` or `record()` must not call `recordOutput()` after destroying the textures it lent,
  unless it recorded a new scene. The device drops passes that name a destroyed texture, with a warning.
- An extra output with a size of its own that is not recorded in every frame gets its scratch targets made anew
  each time, because the pool frees what a whole frame did not use.
- `TargetPool` can keep a target and return the targets of a part of a frame. Callers that use it directly see
  no change.
