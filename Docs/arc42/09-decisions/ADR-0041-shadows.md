# ADR-0041: Shadows

- **Status:** Proposed
- **Date:** 2026-11-24
- **Relates to:** [ADR-0023](ADR-0023-advanced-graphics-on-the-cpu-geometry-path.md),
  [ADR-0040](ADR-0040-per-pixel-dynamic-lighting.md), [ADR-0015](ADR-0015-babylon-modules-as-cmake-targets.md),
  [ADR-0042](ADR-0042-babylon-second-game.md)

## Context

The original game draws one shadow: `sithShadow_RenderThingShadow` puts a textured quad under the player, skipped
underwater and in the Aetherium. Everything else is baked into the level's vertex light. Most levels carry no
dynamic lights at all (the canyon none, the lagoon four, the volcano two, the temple none), so a shadow from
"the light" has nothing to come from in most places.

ADR-0023 kept geometry on the CPU: `rdroid` transforms and clips every face from the camera's view and the GPU
receives view-space positions and normals. A shadow map needs its casters seen from the light. Models are skinned
on the CPU every frame anyway, so submitting them again in world space is cheap. The level's surfaces are only
ever sent in camera space, clipped to the camera's view.

The owner chose four kinds of shadow for M11 (2026-11-24): screen-space contact shadows, character shadows from an
overhead light, the level casting onto characters, and shadows from the dynamic lights (torches, the lighter).

## Decision

Shadows are presentation. The simulation, the visibility pass and the headless traces are unchanged; the Retail
profile and QOL-off builds keep the original blob shadow.

1. **An overhead light.** Character and contact shadows use one fixed light direction (mostly down, slightly
   tilted), not a light from the level data. Its direction and strength are presentation settings; per-level
   values may follow.
2. **Contact shadows** march a short ray through the depth buffer toward the overhead light and toward each
   dynamic light. They need no new geometry and ground characters and props in every level.
3. **Character shadows** come from an overhead shadow map. The model draw also submits its triangles in world
   space as casters; the map is fitted around the visible casters. A screen-space pass reconstructs each
   pixel's position from the depth target, looks it up in the map with filtered comparisons and darkens the lit
   scene. In Enhanced this replaces the blob.
4. **The level casts onto characters** through GPU level geometry used only as a caster: the static world
   surfaces are uploaded once per level in world space and drawn into the same map. The receiving pass applies
   level casters only where the normal target's surface tag marks a character, so the shadows already baked
   into the level are not doubled. The camera's own draw stays on the CPU path.
5. **Dynamic-light shadows** use a six-face shadow map (one layer of a 2D-array depth texture per face) for each
   of the nearest dynamic lights, capped at a small number, sampled per light in the per-pixel shader so only
   that light's contribution is removed. Classic lighting keeps its unshadowed vertex lights.
6. **Babylon additions** (M11.0), game-agnostic and implemented by both the Null and the SDL GPU backend with
   contract tests: comparison samplers, 2D-array textures with a per-attachment layer, and depth bias in the
   pipeline. Depth-only pipelines and sampled depth targets exist already.
7. **Where the code lives** (ADR-0042): the shadow framework (shadow-map allocation and fitting, the receive
   pass, contact shadows, the dynamic-light shadow maps) is Babylon code, reusable by a second game. The
   Jones3D adapter supplies only the casters (models from the model draw, the level geometry) and the light
   choice.

## Consequences

- A second geometry path appears for casters only (models per frame, the level per load). It never draws the
  camera's view, so ADR-0023's CPU pipeline stays the one that decides what is seen.
- The overhead light is an invented light; its direction and strength are tuned by eye and reviewed by the owner.
- Shadow quality costs GPU time per shadow map and light; the options row (Shadows: Classic, Off, On) and the
  light cap bound it.
- The blob shadow remains the Retail look and the fallback when shadows are off or unsupported.

## Amendment (2026-11-26, M11.1 and M11.2)

- **Light:** 35 degrees from vertical at azimuth 30 degrees in the Z-up world, converted to view space from the
  camera basis each frame; reviewed by the owner with the M11.1 screenshots.
- **Character shadows work in view space, not world space** (item 3). Model vertices already reach rdroid in
  the camera's space: `rdModel3_DrawMesh` passes every face of a shadow-casting model in camera space through
  `std3D_AddShadowCasterPolygon`, including faces turned away from the camera, before back-face culling and
  clipping. The adapter fans each polygon into triangles and converts it to the postfx view convention, and the
  receive pass reconstructs view positions from depth. So the overhead map is an orthographic light view fitted
  around the casters' view-space bounds, and no world-space submission is needed for characters. Level geometry
  (item 4) still needs a world-space upload in M11.3.
- **Casters** are the things that get the original blob shadow (`SITH_TF_SHADOW`): rdroid marks their faces with
  `RD_FF_SHADOW_CASTER`, and while `engine.renderer.shadows` is on `rdModel3_DrawMesh` sends all of the model's
  faces, not only the camera-visible ones, through `std3D_AddShadowCasterPolygon`. Things outside the view frustum
  do not cast yet. `STD3D_RS_SHADOW_CASTER` stays for M11.3's receiver mask, and `std3D_DrawsThingShadows` tells
  sithRender to skip the blob; Retail and QOL-off keep the blob.
- **Where the code lives:** `babylon::shadow::DirectionalShadowMap` and `babylon::postfx::ContactShadowEffect` /
  `ShadowReceiveEffect` (ADR-0043); the adapter collects casters, records the maps and the caster mask, and orders the effects
  (contact shadows, character shadows, SSAO) in its output chain, after the water ripples.
- **Characters cast but do not receive (M11.2g).** After the scene pass and before the receive pass, the adapter
  re-draws the frame's scene draws marked `STD3D_RS_SHADOW_CASTER` with their own vertex and index buffers,
  ranges and vertex shaders against the scene depth target, read-only, into a scene-sized mask cleared to 0. A
  fragment that passes the depth test writes 1, so the mask marks a caster's own visible surface. The receive
  pass samples it as `ShadowMapInput::excludeMask`: masked pixels keep their exact input colour, so the hat's
  shadow stays off the face below it while the character still casts onto the scene. The stage runs only when
  the frame's map was recorded and a caster draw was collected; otherwise the receive pass gets no mask.
- **M11.3 reuses the mask.** The same re-draw against the scene depth also identifies the characters for the
  level-shadow receive. The final shape is the include mode in the M11.3 amendment below; the mask need not
  be inverted.
- **M11.6b gentler character and contact shadows.** The owner's play-test found the shadows too strong, razor
  sharp and reaching too far. The character receive passes strength `0.4`, a `0.002`-view-unit minimum penumbra
  that grows by `0.03` per unit behind the caster, a `0.3`..`1.0`-unit fade behind the map, a `3`..`6`-view-unit
  distance fade and a `0.03`..`0.25` luminance gate; contact shadows pass strength `0.5` and a `2`..`4`-view-unit
  distance fade. These are presentation constants in the adapter, tuned at the game's scale, where Indy is about
  `0.2` units tall.

## Amendment (2026-11-26, M11.3)

- **Two maps, one light.** The character map is unchanged. A second `shadow::DirectionalShadowMap` (2048,
  `staticReach` 1.5 view units: the game's scale is about 0.2 units per character height) is fitted around
  the same characters through a `CasterBatch::fitOnly` batch and draws only the level's static set. Both
  maps use the same fixed overhead light and are recorded in the same frame.
- **The reach is a hard limit (M11.6f).** The level map opens with `clampCastersToNearPlane` off, so a
  caster nearer the light than the fitted near plane is clipped rather than clamped to depth 0: only
  geometry close above the characters counts. A moving character caster keeps the clamp so it never pops.
- **The level fit is anchored to the world (M11.6f).** The level map gets `setViewToWorld()` every frame
  from the same camera matrix as its world-to-view batch transforms, so a camera rotation about its own
  position leaves a fixed caster's light fit unchanged instead of turning the texel grid.
- **The level receive is gentle (M11.6f).** Strength `0.3`, a `0.002`-view-unit minimum penumbra that
  widens by `0.03` per unit behind the map, a `3`..`6`-view-unit distance fade and a `0.03`..`0.25`
  luminance gate. There is no distance-behind fade: the receivers are the characters themselves, possibly
  far below a ledge.
- **Level casters are uploaded at level open.** `sithRender_Open` walks `sithWorld_g_pCurrentWorld` and keeps
  the surfaces the renderer draws as solid level geometry (`RD_GEOMETRY_NONE` dropped, translucent adjoins
  dropped, sky and water dropped), fan-triangulates each into world-space triangles and passes the one list
  through `std3D_SetStaticShadowCasters`; `sithRender_Close` clears it. The adapter copies the list and
  uploads it once to a `shadow::StaticCasterSet` on the first frame that needs it. Nothing in the simulation
  changes. Only up-facing level surfaces cast: the light is a fixed overhead light and a room's ceiling faces
  down into the room, so letting it cast would put every indoor character in full shadow, while the top of a
  ledge or overhang faces up and still casts.
- **Include mask.** The level receive is a second `postfx::ShadowReceiveEffect` with
  `MaskMode::Include` and the same caster mask, so only the characters (not the world, whose shadows are
  already baked) receive the level map. It runs before the character receive, which reads its output as the
  scene source; the two passes touch disjoint pixels.
- **Order and freeing.** The level map is recorded after the caster mask and before the contact shadows; the
  level receive runs just before the character receive. The level map and set are freed with the
  character map; the receive effects are part of the output chain and write its scratch targets. Turning the
  option off stops every pass.
- **Contact ray (M11.7c).** The contact-shadow ray is narrowed to `0.04` view units with a `0.02`-unit
  sample thickness, down from Babylon's `0.2` and `0.04` defaults, which reached a whole character height and
  made large, view-dependent patches.

## Amendment (2026-11-29, M11.4)

- **Forward shadows in the per-pixel lit shader (item 5).** Each shadowed light's own term is multiplied by
  its visibility before it joins the pixel's light sum, because a screen-space pass can only darken the whole
  pixel and cannot remove one light's contribution from the already lit scene. Classic vertices never enter
  the per-pixel sum, so Classic lighting is unchanged.
- **One depth array, not cube textures.** Up to `shadow::kMaxPointShadowLights` (4) lights get six 90-degree
  faces each in one 24-layer depth array (D32F, else D24S8): no cube textures in the Babylon render
  interface. Each face is 512 x 512, spans from the fixed near plane 0.005 to the light's `minRadius`, and is
  sampled with a 3x3 PCF. The faces are anchored to the world axes (`setViewToWorld`), so they stay put as
  the camera turns.
- **The light choice is the adapter's.** Babylon never learns what a "torch" is: the adapter ranks the
  enabled lights whose sphere reaches near the focus by `minRadius` over distance from the focus, matches
  them across passes by world position and radius, requires 0.2 s of game time as a candidate before a light
  may take a slot (so a muzzle flash never gets one), keeps a held slot by hysteresis, fades a slot in and
  out over 0.15 s of game time and gives each light a stable slot index while it holds it. Sector point
  lights never reach the per-pixel light list, so they are never candidates.
- **ignoreRadius is a per-fragment discard.** The adapter passes 0.03, so caster surface within that distance
  of the light is discarded from its faces and the hand holding the lighter does not swallow the light while
  the arm and body still cast. The value is measured: Indy's hand mesh lies within 0.0151 of the lighter's
  flame (owner decision 2026-11-28). The play-test raised it from 0.016: on frames drawn between ticks the
  light, which is interpolated as a thing, lags the hand, which follows the interpolated pose, by up to 0.011,
  and the hand then blocked whole cube faces as hard-edged boxes on nearby walls. The discard is per fragment,
  so it applies to static batches too.
- **Casters.** The frame's character casters (they exist while the Shadows option is on) plus, per light, the
  static level triangles within its reach from a CPU `shadow::StaticCasterGrid` built once per level. The
  grid is built from `std3D_SetStaticPointShadowCasters`, a separate list from the M11.3 overhead level
  map's up-facing one: `sithRender_IsSolidShadowCasterSurface` keeps every solid level surface whatever way
  it faces (solid geometry, not sky, water or a translucent adjoin, with all its vertices in the world), so
  walls, pillar sides and overhang undersides cast for the point lights. Each light draws only the triangles
  the grid returns for its `minRadius` sphere.
- **Off is byte-identical.** The shadowed draws use a separate lit fragment-shader variant (the same source
  with `STD3D_LIGHT_SHADOWS`, expanded at configure time because `babylon_add_shaders` compiles one
  self-contained file) and its own pipelines. The maps open only once a light actually gets a slot, so with
  the option off, no lights chosen, no lit draws, no camera transform or a failed map the command stream is
  exactly the path without the option. Presentation only; the traces are unchanged.
- **Space.** The maps run in the lit shader's view space, so the uniforms pass through unchanged: the adapter
  gives the lights, the character casters and the world-space static triangles their transforms into that
  space and hands `PointShadowUniforms` to the binding as recorded.

## Amendment (2026-11-29, M11.4b): torch shadows

- **Flames are shadow-only emitters.** The wall torches, flame bowls, lanterns and lamps have no dynamic
  light: their glow is baked into the level, and the sector lights do not sit on the flames (a headless
  survey of the volcano found 9 of 37 within 0.05 of a flame). Giving each flame an additive light would
  double its baked glow, so a flame instead becomes an emitter that adds no light and only shadows the
  characters that block it. The owner set the rules: characters only, its own option, and every flame type.
- **The game layer lists the models.** `sithRenderShadowEmitters` holds a table of 15 flame and lamp models
  with each one's flame offset and a strength scale, and turns a drawn, enabled, visible listed model
  without a dynamic light of its own within the camera reach into a world-space `StdShadowEmitter`.
  `std3D_SetShadowEmitters` hands the accumulated list to the renderer in world space; nothing enters the
  camera light list, the CPU lighting or the simulation.
- **The adapter shares the point-shadow slots.** The emitters are ranked with the dynamic lights in the same
  four point-shadow slots, and an emitter's map records only the frame's character casters, never the static
  level triangles. Each slot carries the emitter's strength next to the dynamic lights' binding.
- **The lit shader darkens the baked colour.** For each emitter slot the shadowed lit shader multiplies the
  baked colour by `1 - s * fade * ramp * max(N.L, 0) * (1 - visibility)`, where `s` is the per-model
  strength, `fade` the slot fade and `ramp = 1 - smoothstep(0, reach, d)` over the emitter's reach. An
  emitter thus darkens the baked light by up to a fixed fraction of it rather than adding a light. Babylon is
  unchanged: no new Babylon interface, no new pass, only the adapter and the shader.
