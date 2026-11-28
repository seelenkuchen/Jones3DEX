# Overview: classic look and Enhanced defaults

These frames are used in the main [README](../../../README.md). Each pair shows **the same present of one headless
GPU run**, rendered twice by the build that merged M11.3 and the shadow fixes into develop (2026-11-28). Rendering
used Mesa lavapipe at 1920x1080, a fixed 50 Hz tick, the owner's report saves and no input, and the screenshot is
present 1650. The frames are downscaled to 1280 wide, and the close-ups are 1:1 crops. Lavapipe renders on the CPU,
so the images show the picture, not performance. The raw BMPs contain game data and are not committed.

- **Enhanced defaults:** the Enhanced profile's own `Jones.cfg` defaults.
- **Classic look:** every graphics enhancement off: `perPixelLighting` false, `antiAliasing` 0, `sharpening` 0,
  `bloom` 0, `lightShafts` 0, `lensFlare` false, `water.ripples` false, `contactShadows` false, `shadows` false,
  `ssao` 0, `motionBlur` 0, `dof.gameplay` false, `toneMapping` 0 (all under `engine.renderer`) and
  `graphics.anisotropicFilter` 1. Smooth surface light has no key and stays on.

| Spot | Classic look | Enhanced defaults |
| --- | --- | --- |
| Ruins, open floor | ![](ruins-classic.png) | ![](ruins-enhanced.png) |
| Canyon, by the rock pillar | ![](canyon-pillar-classic.png) | ![](canyon-pillar-enhanced.png) |
| Indy close up (1:1 crop of the row above) | ![](indy-classic.png) | ![](indy-enhanced.png) |
| Canyon, in the gap | ![](canyon-gap-classic.png) | ![](canyon-gap-enhanced.png) |

In the Enhanced frames Indy casts a real shadow from the overhead light in place of the blob (ruins), his hat shades his face and the overhead light shades his figure. Ambient occlusion
darkens the rock creases, and bloom and light shafts soften the bright sky. The two small bright spots on Indy in the
close-up are lens-flare ghosts from the sun.
