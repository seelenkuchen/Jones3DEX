# Shadows (README images)

Frames from the headless Babylon build of `develop` (after PR #24) at 2560x1440 with Mesa lavapipe, the owner's
report saves, present 1650, no input, recorded 2026-11-29. "On" uses the Enhanced defaults; "off" sets
`engine.renderer.shadows`, `contactShadows`, `lightShadows` and `torchShadows` to false and leaves everything else
at the Enhanced defaults. Lavapipe renders on the CPU, so these show the picture, not performance. The raw BMPs
contain game data and are not committed; the whole frames are downscaled to 1280 (the banner to 1600), the
volcano close-ups are 1100 x 820 native crops.

| Image | Save | Notes |
| --- | --- | --- |
| `hero-volcano.png` | report-009 | README banner: Indy with the lighter by the mask panel, wall torches on the right |
| `volcano-off/on.png`, `volcano-indy-off/on.png` | report-009 | His shadow across the floor (overhead character shadow plus contact shadows) |
| `canyon-off/on.png` | report-003 | The canyon gap: the level geometry shades Indy (M11.3) |

The lighter pair in the README is from [M11.4](../M11.4/README.md).
