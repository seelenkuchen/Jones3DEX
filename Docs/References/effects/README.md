# Particles and firelight (README clips)

Short looping clips (animated WebP) from a test build of the combined effects work, recorded headless with Mesa
lavapipe on 2026-12-24. In each pair both clips show the same moments of the same run. "On" uses the Enhanced
defaults; "off" sets `engine.renderer.particles.enhanced` and `engine.renderer.firelight.flicker` to false (for the
minecar `engine.renderer.minecarLamps`, for the sky `engine.renderer.starrySky`) and leaves everything else alone. The game state at the end of each pair is identical. Lavapipe renders on the CPU, so these show
the picture, not performance.

| Clip | Scene | Notes |
| --- | --- | --- |
| `snow-off/on.webp` | Opening cutscene of the Shambala level | Unstaged: the level's own snow |
| `lighter-off/on.webp` | report-009, a dark temple room, no input | Unstaged: the lighter is already lit in the save; the flame and its glow move with the light; cropped |
| `glass-off/on.webp` | Start of the river level | **Staged:** the test build breaks the stained-glass effect next to Indy, where the game has no window; cropped |
| `explosion-off/on.webp` | Start of the Return to Peru level (`17_pru`) | **Staged:** the test build sets off a bazooka blast next to Indy; cropped |
| `minecar-off/on.webp` | A cart ride in King Sol's Mines (`12_sol`), at top speed | **Staged:** the test build puts Indy into the cart; recorded 2026-12-25 |
| `sky-off/on.webp` | Opening shot of the Pudovkin ship level (`10_sea`) | Unstaged; rendered at 1920x1080, an 840 x 560 crop; recorded 2026-12-25 |

The clips are 560 pixels wide, rendered at 1280x720, the lighter at 1920x1080 (the lighter is a 560 x 420 crop, the glass a 560 x 400 crop, the explosion a scaled 700 x 500 crop). The staging code and the raw frames are
not committed.
