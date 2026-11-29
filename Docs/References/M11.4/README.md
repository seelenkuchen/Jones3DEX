# M11.4: light shadows (for review)

Frames from the headless Babylon build of branch `m11.4` (after M11.4 T6) at 2560x1440 with Mesa lavapipe and the
Enhanced defaults (Per-pixel lighting, character shadows and contact shadows on). Recorded 2026-11-29. The raw BMPs
contain game data and are not committed; these are downscales and native-resolution crops.

`report-006`, Indy pulls out the lighter (the headless input script's `control lighter` at engine frame 1800);
present 3500 of two runs that differ only in `engine.renderer.lightShadows`. The headless runs use a fixed 50 Hz
tick and identical input, so both runs reach the same game state (the simulation traces are byte-identical with
the option on and off, and against `develop`).

- **Off**: `engine.renderer.lightShadows` false, which is today's image.
- **On**: the lighter (`zippo_glow`, minRadius 0.6) holds one shadow slot. Indy's body and the level within the
  light's reach are drawn into its six 512 x 512 cube faces; the lighter's term in the per-pixel shader is
  multiplied by the visibility (3x3 PCF). Caster surface within 0.03 of the flame, which is Indy's hand and most of his forearm, is skipped
  so the hand doesn't swallow the light.
- **Difference x6**: where On is darker than Off.

| | Off | On | Difference x6 |
| --- | --- | --- | --- |
| Whole frame (downscaled to 1280) | ![](lighter-off.png) | ![](lighter-on.png) | |
| Indy, native crop | ![](lighter-indy-off.png) | ![](lighter-indy-on.png) | ![](lighter-indy-diff.png) |

What to look for:

- Indy's body casts the lighter's shadow onto the floor to his left, away from the raised hand (the gap between his
  legs shows in the difference image). It is subtle here because the level's own light dominates this courtyard;
  the lighter's share of the floor colour is small.
- His far arm and side darken a little where his own body is between them and the flame.
- No stripes, acne or a shadow from the hand holding the lighter.

Not shown yet:

- Torches: the volcano's wall torches (`voltorch` with a `torchflame`) have no dynamic light; their glow is baked into
  the level and the sector lights, so they cast no light shadows. A carried torch with a thing light would.
- A dark room, where the lighter is the main light and the shadow should be much stronger.
- Performance on a real GPU: lavapipe only says it runs. One light records 6 depth passes a frame, four lights 24.
