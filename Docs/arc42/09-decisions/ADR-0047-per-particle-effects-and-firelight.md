# ADR-0047: Particles and firelight are restyled while drawing

- **Status:** Accepted
- **Date:** 2026-12-24
- **Relates to:** [ADR-0040](ADR-0040-per-pixel-dynamic-lighting.md), Enhancements E5

## Context

In the PC game a particle cloud is one thing: every particle has the same age, size and colour, and the whole
cloud grows and fades as one clump. Snow, sparks and breaking glass look flat because of it. The Nintendo 64
version gives every particle its own speed, life and colour, throws a ring of embers out of big explosions, and
lets firelight flicker. The owner wants those effects in the Enhanced profile (2026-12-24).

The simulation must not notice. Cloud radius, orientation and vertex count come from the game's random numbers and
are saved in savegames, so changing them would break the retail trace and old saves.

## Decision

1. **Only the drawing changes.** The game keeps creating, moving and ending the original clouds. When a cloud with a
   known style is drawn, `rdParticleEffect_Evaluate` works out each particle's position, size, colour and turn from a
   seed (the thing's signature), the particle's number and the cloud's age. It is a pure function with its own hash:
   no stored particles, no `SITH_RAND`, nothing to save.
2. **Styles are looked up by template name** (`sithParticleStyle`). A cloud with an unknown name draws as before,
   so modded levels keep their look.
3. **Firelight works the same way** (`sithFirelight`): the drawn copy of the light changes, never the thing. Only
   the lighter and open flames flicker; lanterns and lamps stay steady. The lighter's flame (two crossed quads on the
   hand model) and its glow are stretched and leaned while they are drawn, from the same flicker.
4. **The explosion ring** has no cloud in the PC game, so `sithExplosionRing` keeps a small list of its own (at most
   eight rings), filled by blasts that do damage with a range of 0.4 or more above water. It isn't saved and is
   cleared with the level. It uses a dust material the level has already loaded; it never loads one.
5. **Three options,** on in Enhanced and off in Retail: `engine.renderer.particles.enhanced`,
   `engine.renderer.firelight.flicker` and `engine.renderer.minecarLamps`. Off gives the drawing of the version before them.
6. **Clean source.** The Nintendo 64 version was studied for what it does, in the
   [n64-ijim-decomp](https://github.com/fzurita/n64-ijim-decomp) project; no code or data was copied.
7. **Minecar lamps follow the car's speed** (`sithMineCarLamps`), again only in the drawn copy of the light. The
   factors are a pure function of the car's speed, its signature and the render game time, so nothing is stored or
   smoothed over time. A light counts as a rear light only when the car it is attached to lists it; trucks, jeeps
   and boulders on tracks are left alone. The rear light grows only with per-pixel lighting, because per-vertex
   lighting would show it on whole wall polygons.

## Alternatives considered

- **A particle system in Babylon with stored particles:** needs its own state, reset and pause handling, and a second
  game that wants it. It can come later; the maths here has no game types beyond the vector ones.
- **Changing the clouds themselves:** simpler drawing, but it changes random numbers and savegames.
- **A screen-space snow overlay (the first idea for E5):** snow would follow the camera and fall indoors.

## Consequences

- Pausing, the fixed simulation tick and loading a save need no special handling: the same age gives the same picture.
- Snow draws 16 flakes per cloud particle. With all snow spots of a level running at once this costs about 5 ms
  of processor time per frame on the test machine, and 1 to 2 ms is expected in play.
- The river level's snow clouds are 40 m wide, so their flakes would be too far apart to see. For these clouds three of
  four flakes repeat in a 20 m box around the camera, fixed in the world and only inside the cloud, and a cloud around the
  camera is drawn even when its centre is in a sector out of view. A few flakes can show indoors under such a cloud until
  it ends (5.5 seconds).
- A new particle template needs a style entry to get the new look.
