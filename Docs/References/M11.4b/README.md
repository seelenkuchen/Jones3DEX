# M11.4b: torch shadows (for review)

Headless Babylon build of branch `m11.4b` at 2560x1440 with Mesa lavapipe, the owner's `report-009` save (Indy by the
mask panel with two wall torches about half a unit away, the lighter lit), present 1650, Enhanced defaults. Recorded
2026-11-29. The crops are 1400 x 900 around Indy, downscaled to 700 wide.

| | Image |
| --- | --- |
| Whole frame, Torch shadows on | ![](frame-on.png) |
| Off | ![](indy-off.png) |
| On (reach 0.6, strength 0.35, the first committed values) | ![](indy-on.png) |
| Reach 1.0, strength 0.5 (chosen 2026-11-30, the current default) | ![](indy-r10.png) |
| Comparison only: reach 1.5, strength 0.6 | ![](indy-r15.png) |
| Difference x8, Off vs reach 1.5 | ![](indy-diff-r15.png) |

Mean darkening over the whole frame against Off: 0.0003 levels with the committed values, 0.03 with reach 1.0 /
strength 0.5, 0.08 with reach 1.5 / strength 0.6.

What it shows:

- The emitters work: the two torches above Indy take point-shadow slots and his body darkens the baked light they
  would reach.
- At the measured values the effect is almost invisible here. The torches hang about 0.4 above the floor and the baked
  torch glow is concentrated within 0.3 of the flame (the survey: about 20 % above the surroundings next to a
  torch, nearly nothing at 0.6), so Indy's shadow falls where the torch adds little.
- Stronger values make the shadow visible on Indy's back and the floor beside him, but they are no longer
  "realistic" in the sense of only removing the torch's measured share of the baked light.

Not shown yet: a dark corridor where torches dominate (temple or Olmec levels, reachable with `jumplevel` and `warp`),
real-GPU timing.
