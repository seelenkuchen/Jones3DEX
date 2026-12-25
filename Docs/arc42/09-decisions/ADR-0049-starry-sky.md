# ADR-0049: Stars are drawn on the night sky faces

- **Status:** Accepted
- **Date:** 2026-12-25
- **Relates to:** [ADR-0046](ADR-0046-hdr-once-per-frame-ldr-per-output.md),
  [ADR-0047](ADR-0047-per-particle-effects-and-firelight.md)

## Context

One level has a night sky, a horizon sky with the picture `sea_sky_night_large.mat`: clouds over a dark blue with a
few hundred painted stars, most of them faint and one or two texels wide. At 2560x1440 a texel covers several pixels, so
they show as squares, or as soft discs where the depth of field blurs them. The owner wants real stars and now and then a
shooting star in the Enhanced profile. The simulation, savegames and every other level must stay as they are.

The sky isn't an object: every sky surface that is seen is drawn as a polygon at the depth 0.99996948, with
texture coordinates that make it look like a flat picture far above.

## Decision

1. **The stars are data made from a hash** (`sithStarField`): 2,048 directions with colour, brightness, size and
   twinkle, always the same ones. Shooting stars come from the render game time alone: one in each window of 13 s,
   starts 8 to 18 s apart. No `SITH_RAND`, no clock, nothing to save; a pause holds them.
2. **They are drawn where the sky was drawn** (`sithStarrySky`). `sithRender` reports the clipped polygon of every
   night sky face. After the opaque surfaces were flushed, a star whose centre lies in one of these polygons is drawn
   as a small textured quad at the depth of the sky, with the depth test and without writing depth. Level geometry
   hides it, and the pixels keep the sky tag for the light shafts and the lens flare.
3. **The sky is drawn with a clean copy of its picture** (`sithSkyPicture`), so only the round stars show. A texel more
   than 10 of 255 brighter than the median of the 7 x 7 texels around it gets the mean of the others there; clouds are
   larger than the window and stay. Then a 9 x 9 binomial filter evens out the dither of the 16-bit picture. Both work
   across the borders, because the picture tiles. The copy has 32 bits, so the smooth colours don't band. The game's
   material and texture are only read. A picture that can't be read, is larger than 2048 texels, has alpha or several cels
   gets no copy and is drawn as it is.
4. **Clouds hide stars** through a 64 x 64 mask of that copy (`sithSkyCloudMask`), sampled where the picture lies on the
   screen at the star.
5. **Sizes follow the render height** and never go under 1.3 pixels; a star that would be thinner is drawn dimmer
   instead, so it doesn't flicker when the camera moves.
6. **The depth of field leaves a starry sky sharp.** It blurs the far distance most, which turned the stars into a few
   smudges. `sithRender` tells the renderer with `std3D_SetSharpSky` in each frame whether the sky has stars, and
   the composite pass then keeps the pixels at the sky's depth. Within the blur's radius of blurred geometry they still
   blend into the blur, so the horizon at sea keeps its soft edge.
7. **Night skies are looked up by material name** in one table, so another level needs one more entry.
8. **One option,** `engine.renderer.starrySky`, on in Enhanced and off in Retail. Off, the sky has its own material,
   nothing is added and neither the copy nor the star texture is made; switching it on in a level makes them.

## Alternatives considered

- **A new sky picture with stars in it:** needs replacement game data, and stars would be as coarse as its texels.
- **Stars in a full-screen pass that reads the sky tag:** follows the sky exactly, but the pass needs the camera, the
  cloud picture and the level's sky mapping in Babylon, which knows none of them.
- **Keeping the painted stars and blurring the sky as before:** blurs the round stars with them.
- **Drawing the stars after the depth of field:** the depth of field runs in the output chain, after everything else of
  the scene; the stars would lie over water, particles and characters.

## Consequences

- The clouds of the night sky are no longer blurred while the option is on, also in cutscenes. The filter of the clean
  copy keeps their texels from showing.
- The clean copy takes about 13 ms and 1 MB for the game's picture of 512 x 512 texels, once per level.
- About 700 quads are drawn in a frame that shows much sky, for roughly 0.2 ms of processor time.
- A star is shown or hidden as a whole by its centre, so one at the edge of a cloud or of a sky polygon doesn't get cut.
- The brightest stars stay below what the light shafts and the lens flare take for a sun.
