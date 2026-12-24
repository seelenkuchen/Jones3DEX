# ADR-0046: HDR effects run once per frame, LDR effects once per output

- **Status:** Accepted
- **Date:** 2026-12-24
- **Relates to:** [ADR-0043](ADR-0043-babylon-postfx-module.md), which this refines

## Context

`postfx::Chain::record()` (ADR-0043) runs all effects in one call: the HDR effects, the tone map, the LDR effects.
A screenshot or the flight recorder needs the frame a second time, in another texture and sometimes at another
size. Running everything again is wrong as well as slow: some HDR effects carry state from frame to frame (a
smoothed strength, temporal history), so a screenshot would change the frames after it.

## Decision

1. **The chain is split at the tone map.** `recordScene()` runs the HDR effects once per frame and keeps the result.
   `recordOutput()` runs the tone map and the LDR effects from it, for the window and again for every screenshot.
2. **Only HDR effects may carry state between frames.** The tone map and LDR effects depend on their settings and
   the pass context alone, because they may run several times for a frame, or not at all.
3. **`record()` stays** for callers with one output. It does both parts and records the same commands as before.

How long the kept result lives, and what happens to the scratch targets, is documented in `Chain.h` and `TargetPool.h`.

## Alternatives considered

- **Run all effects again for a screenshot:** advances the effects with state twice.
- **Keep a copy of the finished image:** has the window's size and settings, and costs a copy in every frame.

## Consequences

- An effect with temporal history has to be an HDR effect.
- A capture never runs an HDR effect. It shows the scene of the last present; before the first present of a back
  buffer it shows the scene without the HDR effects.
- At 2560x1440 with every effect on, the live color and depth targets fall from about 720 MB to 440 MB (measured
  2026-12-24 on a software driver, counted from the texture sizes, without the flight recorder's frames).
- One scene-sized target stays reserved between frames. The pool kept it allocated before too.
- A caller must not ask for another output after destroying the textures it lent, unless it records a new scene.
