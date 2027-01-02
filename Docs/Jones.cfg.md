# Jones.cfg Reference

`Jones.cfg` is the JSON configuration file used by OpenJones3D.

The engine creates it automatically on first launch and keeps it auto-saved while the game is running. Missing keys are written out on demand, so the file gradually fills itself with defaults and the values chosen in the in-game dialogs.

## Location

The windowed game writes `Jones.cfg` to a per-user directory, so it runs from a read-only AppImage or a
shared install. The directory is chosen once at startup, in this order:

1. `--user-dir <dir>` on the command line.
2. The executable's directory, when its `GameData` folder holds the complete game data. This is the setup
   wizard's **Next to the game** choice.
3. The platform user directory: `~/.local/share/Jones3DEX/` (or `$XDG_DATA_HOME/Jones3DEX/`) on Linux,
   `%APPDATA%\Jones3DEX\` on Windows, and `~/Library/Application Support/Jones3DEX/` on macOS.

When the user directory has no `Jones.cfg`, the game copies the one in the working directory there.
When it has no `.nds` savegame, it copies the saves from the old save folder next to the data. The old
files are left in place. Screenshots, key sets, the log file, the error file and `datacheck.txt` are
written to the user directory.

Headless runs (`Jones3D-headless`) default to the working directory and accept `--user-dir <dir>` too,
so tests and traces keep their paths unless asked otherwise. A headless run has no dialogs: to load a
save, pass `--load <save.nds>` and set `startMode` to 1 (load game).

## Format and behavior

- The file format is JSON.
- The engine writes a top-level `"version"` key when it creates a new file.
- Many legacy settings are mapped from the old Windows Registry names into JSON keys.
- Most display, control, and gameplay settings can still be changed from the built-in dialogs.
- Some keys are engine-managed and may be rewritten automatically after you change settings in-game.

Defaults below assume the standard build with `JONES3D_QOL_IMPROVEMENTS=ON` unless stated otherwise.

## Example

```json
{
  "version": "1.0.0",
  "graphics": {
    "window": false,
    "width": 1280,
    "height": 720,
    "bpp": 32,
    "refreshRate": 60,
    "mipmapFilter": 2,
    "mipmapAutoGen": true,
    "anisotropicFilter": 8,
    "msaa": {
      "enabled": true,
      "samples": 4
    }
  },
  "engine": {
    "sim": {
      "fixedTick": 50
    },
    "renderer": {
      "hipoly": true,
      "renderScale": 1.0,
      "antiAliasing": 1,
      "bloom": 1,
      "sharpening": 0.3,
      "toneMapping": 1,
      "exposure": 1.0,
      "frameLimit": 0,
      "texturePixelated": false,
      "fog": {
        "enabled": true,
        "density": 1.0
      }
    }
  },
  "sound": {
    "volume": 1.0,
    "swmixer": {
      "falloff": 2
    }
  },
  "gameplay": {
    "modernDefaultRun": true,
    "bloodSplatter": true,
    "quickWhip": true,
    "easierMoves": true,
    "autoGrabLadders": true,
    "keepPushing": true,
    "fasterMoves": true
  }
}
```

## Enum values

### `startMode`

| Value | Meaning |
| --- | --- |
| `0` | Start game |
| `1` | Load game |
| `2` | Developer dialog |
| `3` | Sound settings |
| `4` | Display settings |
| `5` | Main menu (windowed Babylon build) |

In the windowed Babylon build, a missing `startMode` and the value `2` (the developer dialog, which
has no screen any more) both open the main menu. `0`, `1`, `3` and `4` keep their meaning, and a
`--load` path still loads that save directly. The headless runs and the Null column keep the values
above unchanged; a headless run loads the save given with `--load` only when `startMode` is `1`, and
cancels when `--load` is absent.

### `log.mode`

| Value | Meaning |
| --- | --- |
| `0` | No extra output |
| `1` | Console |
| `2` | More detail in the log file, by `log.level` |

The game writes its [log file](#log-file) in every mode.

### `log.level`

| Value | Meaning |
| --- | --- |
| `0` | Errors only |
| `1` | Normal |
| `2` | Verbose |

With `log.mode` `2`, level `1` adds the status messages of the game while it is played (the quick whip, the
interaction prompt and so on) to the log file, and level `2` also the debug messages. Level `0` adds nothing.

<a id="log-file"></a>
### Log file

Every run writes `JonesLog.txt` in the user directory ([Install.md](Install.md#settings-saves-and-logs) names it),
whatever `log.mode` says. At the start the last run's file becomes `JonesLog-previous.txt`; older ones are not kept.
After a crash, start the game at most once before you save the files, or the log of the crash is gone. When the file
can't be written, the game runs without it.

- **Contents:** the game version, the operating system, the graphics backend, the graphics card and its driver, the
  sizes of the window and the picture, the `graphics` and `engine.renderer` settings stored in `Jones.cfg` (a setting
  that isn't listed has its default), every level and savegame loaded, messages of SDL and its GPU layer, and all
  warnings and errors. The first graphics error starts with `FIRST GRAPHICS ERROR`.
- **Lines** start with the seconds since the start of the program. A message that keeps coming is written once and
  then counted: `(repeated 57 more times) ...`. The last line is `The game closed without a crash.`; when it is
  missing, the game crashed, was stopped from outside or is still running. A fatal error the game reports itself also
  ends without it. When the graphics card stops responding, the last line is
  `The game closed because the graphics card stopped responding.`
- **Size:** at most 2 MB (2,000,000 bytes) per file, so about 4 MB for both. When the file is full, the first 256 KB
  and the newest 800 KB stay, and a line between them says how many lines were dropped. If the first graphics error
  was one of them, it is repeated there. A line longer than about 4000 bytes is cut.
- **Left out:** the home folder and the user name in paths (`<home>`, `<user-dir>` and `<user>` stand for them), the
  computer name, environment variables, and the console and multiplayer messages. The names you give your saves and
  folders outside of the home folder do show.

The `Jones3D-headless` runner of the Babylon column writes the same file into its `--user-dir`, or into the working
directory without one. The Null column writes no log file.

### `graphics.mipmapFilter`

| Value | Meaning |
| --- | --- |
| `0` | None |
| `1` | Bilinear |
| `2` | Trilinear |

### `graphics.anisotropicFilter`

Anisotropic filtering level for world and model textures, used by draws that request it. It never
applies to the HUD, the 2D layer or menus.

| Value | Meaning |
| --- | --- |
| `1` | Off |
| `2` | Up to 2 samples |
| `4` | Up to 4 samples |
| `8` | Up to 8 samples (Enhanced default) |
| `16` | Up to 16 samples |

An old boolean value is still accepted: `true` reads as `8` and `false` as `1`. A hand-edited value
between the steps snaps down to the next one, and the backend clamps to the device's limit.

### `engine.renderer.geometry`

| Value | Meaning |
| --- | --- |
| `0` | None |
| `1` | Vertex |
| `2` | Wireframe |
| `3` | Solid |
| `4` | Full |

### `engine.renderer.lighting`

| Value | Meaning |
| --- | --- |
| `0` | None |
| `1` | Lit |
| `2` | Diffuse |
| `3` | Gouraud |

### `engine.renderer.fov`

The player's Field of view, in horizontal degrees at 4:3, the same unit as the camera's FOV. It applies to the normal first-person and third-person gameplay cameras; cutscene cameras and any FOV a COG or the `fov` console command sets keep their authored value. The range is `60` to `110`. `0` or a missing key means the original default, `90`.

This is presentation only. The renderer keeps drawing at the chosen FOV, but the simulation's visibility marks (`SITH_TF_SEEN`, `SITH_SECTOR_SEEN` and `renderFrame`, which feed `SIGHTED` COG messages, AI wake and visibility queries) come from a separate pass at the default FOV, so changing the option does not change the game.

### `engine.renderer.renderScale`

The internal resolution of the 3D scene as a multiple of the game's video mode, clamped to `0.5`..`2.0` and
to the device's texture limit. Values above 100% supersample the scene; the final tone-map pass resolves it
to the presented size with linear filtering. The video mode, screen coordinates, the 2D/movie layer's image
and save thumbnails stay display-sized, and menus stay at the window's native resolution. Default `1.0`
(100%). Read when the display opens, so a changed value applies on the next display restart.

### `engine.renderer.antiAliasing`

`1` runs SMAA 1x on the tone-mapped 3D scene at the presented resolution; `0` presents the plain tone-mapped
image, byte-identical to before the option existed. Default `1` in Enhanced builds and `0` in Retail and
QOL-off builds. The HUD, menus and prompts are unchanged. Read when the display opens.

### `engine.renderer.sharpening`

One contrast-adaptive sharpening pass (AMD FidelityFX CAS, sharpen-only) on the presented-size 3D image,
after SMAA or the tone map and before the HUD layer composite, clamped to `0`..`1`. The Options row offers
Off, Subtle, Normal or Strong = `0`, `0.3`, `0.5`, `0.8`. Default `0.3` in Enhanced builds and `0` in Retail and
QOL-off builds; `0` skips the pass. Read when the display opens.

### `engine.renderer.texturePixelated`

`true` uses nearest minification and magnification for world and model textures, for the original sharp,
blocky look; the mip filter still follows `graphics.mipmapFilter`. `false` uses linear filtering where the
game asks for it. Default `false` in every build. The HUD, 2D layer and menus are unchanged. Read when the
display opens.

### `engine.renderer.bloom`

An HDR effect of the output chain, the last one before the tone map (see the
[order of a frame](arc42/05-building-blocks/Rendering-And-Visibility.md#the-order-of-a-frame)): a half-size
soft-knee luminance prefilter (threshold `0.6`, knee `0.3`), a downsample chain to 1/32 of the scene, additive
tent upsamples back to 1/2, and a composite that adds the result times the strength to the scene. Off, Subtle, Normal or Strong = `0`, `1`, `2`, `3`, with
strengths `0`, `0.15`, `0.3`, `0.5`; the default is `1` (Subtle) in Enhanced builds and `0` in Retail and
QOL-off builds. The scene is display-referred, so the soft knee lets bright values below 1.0 glow. The HUD
layer, menus and prompts come after the output chain, so no effect touches them. What the game writes into the
back buffer itself, such as the intro movie, is part of the scene and passes through the chain. `0` skips the
effect. Read when the display opens.

### `engine.renderer.toneMapping`

The curve the final pass applies after multiplying exposure: `0` clamps each channel to `0`..`1`
(byte-identical to the pre-M9.10 defaults), `1` is Khronos PBR Neutral, and `2` is the Narkowicz 2015 ACES
fitted curve. Default `1` in Enhanced builds and `0` in Retail and QOL-off builds. There is no transfer
function, so the output gamma is unchanged. Read when the display opens.

### `engine.renderer.exposure`

Multiplies the scene colour before the tone-map operator, clamped to `0.5`..`2.0`; `1.0` leaves it
unchanged and is the default in every build. Read when the display opens.

### `engine.renderer.brightness`

The calibration gamma the final tone-map pass applies after the operator:
`pow(saturate(x), 1 / brightness)`, clamped to `0.6`..`1.8`; `1.0` is the identity and skips the pow, and is
the default. On the first windowed start, when the key is missing, the brightness calibration screen runs
after the setup wizard and before the main menu; later, Options > Display > "Brightness..." opens it. Read
when the display opens, and the calibration screen also applies it to the open frame owner at once.

### `engine.renderer.colorGrading`

A subtle colour preset applied in the final tone-map pass after the operator and before brightness, from a
32^3 lookup table generated in code at startup and stored as a 1024 x 32 `Rgba8` strip of 32 slices:
Neutral, Warm, Cool, Adventure, Vivid or Muted = `0`..`5`. Neutral (`0`) skips the lookup, so the presented
image is byte-identical to before the option existed, and is the default in every build and both profiles.
The HUD, menus and prompts come after the pass and are unchanged. Read when the display opens.

### `engine.renderer.dof.cutscenes`, `engine.renderer.dof.gameplay` and `engine.renderer.dof.strength`

Depth of field softens the 3D scene away from the camera's focus, as an HDR effect of the output chain, after the motion blur and before the light shafts. Both toggles are on by default in Enhanced builds and off in Retail and QOL-off builds. `engine.renderer.dof.cutscenes` applies it to cutscene cameras, where geometry both nearer and farther than the focus softens; `engine.renderer.dof.gameplay` applies it to the normal gameplay cameras, where only the far background softens, and starts at six times the focus distance and at least 1.5 world units away (the gameplay focus, camera to Indy, is about 0.2 units), and is full after another twenty-four times the focus or at least 6 units, so Indy, the foreground and nearby level geometry stay sharp. The focus is the camera's focus thing, read each frame from the camera without touching the simulation. `strength` is `0.5`..`2.0` (default `1.0`) and scales the gather radius. While a night sky shows stars (`engine.renderer.starrySky`) the sky stays sharp in both modes. Both options off, or no focus input, skip the effect and the image is byte-identical to the path without it. The HUD, menus and prompts are composited after and are never softened.

The circle of confusion is computed from the scene depth target with the frame's near and far planes; a half-resolution 20-tap disc gather weighted by it is composited back over the HDR scene. The renderer smooths the focus distance over about 0.2 s of game time. The values are read when the display opens, so a changed value applies on the next display restart like the other Display options.

### `engine.renderer.water.ripples`

Water ripples animate the water surfaces that the normal target tags with the water surface value, as the output chain's first HDR effect, before the contact shadows. It is a toggle, on by default in Enhanced builds and off in Retail and QOL-off builds. On a water-tagged pixel the HDR scene is sampled at a small offset from two scrolling sine layers whose phase follows the frame's game time, so the water pauses when the game does; a faint view-dependent highlight is added. The offset is a constant fraction of the output height, the same number of pixels in x and y, so it looks the same at every resolution and render scale, and a sample that takes in a non-water pixel falls back to the unoffset sample, so geometry next to the water never smears in. Every other pixel is copied unchanged. The tag follows the level's water flag on surfaces: it is on rivers such as Tian Shan's and on most walls, floors and water surfaces seen from inside the water, but not on the top of a pool seen from dry land, which stays as it is. Off skips the effect, so the image is byte-identical to the path without the option. Screen-space reflections are not built: translucent water does not write depth, so the depth target at a water pixel holds the scene behind it rather than the water plane. The HUD, menus and prompts are composited after and are never touched. Read when the display opens, so a changed value applies on the next display restart like the other Display options.

### `engine.renderer.particles.enhanced`

Enhanced particles draw the cloud templates that have a style (the snow, spark, ember, plume, spray,
mist, bubble, dust, shard, leaf, magic and fountain families) as many separate camera-facing alpha
flakes evaluated per particle from a deterministic style rather than the single classic cloud quads.
It is a toggle, on by default in Enhanced builds and off in Retail and QOL-off builds. The style
depends on the template name; its radii and speeds are scaled from the cloud's `maxRadius` and
`growthSpeed`. Every flake fades through its own colour and alpha curve, and the cloud's own
`msecBorn` and remaining life give its age. Big explosions also add a short ring of ember particles
that expands to about 1.5 times the blast range, unless the explosion is underwater. The simulation is unchanged: no random calls, cloud radius, orientation, vertex count, flags or
savegames change, and every other cloud, or everything with the option off, draws exactly as before.
The Options > Display row, "Enhanced particles", sits directly after "Water ripples" and applies at
once; the key is also read when the display opens, so a stored change applies on the next display
restart like the other Display options.

### `engine.renderer.contactShadows`

Screen-space contact shadows ground objects against nearby geometry, as an HDR effect of the output chain, after the water ripples and before the character shadows, so ambient occlusion and every later effect read the shadowed image. It is a toggle, on by default in Enhanced builds and off in Retail and QOL-off builds. Babylon's postfx `ContactShadowEffect` (ADR-0043) draws it. One fixed overhead light, 35 degrees from vertical and 30 degrees in azimuth in the Z-up game world, is converted to the shader camera's view space from the transform `std3D_SetCameraTransform` supplies; without a camera transform the effect is skipped. A short ray, `0.04` view units long with a `0.02`-unit sample thickness, is marched through the depth target toward that light, and only ordinary surfaces (the normal target's alpha carries the ordinary surface tag, class 3) darken. The composite is `0.5` strong, so a fully blocked pixel keeps half its brightness, and the shadow fades out between 2 and 4 view units of view distance, a few body lengths at the game's scale where Indy is about 0.2 units tall. Sky-tagged, water-tagged, empty and the `0`..`0.1` first-person overlay pixels are returned unchanged, as are the HUD, menus and prompts. With character shadows on, characters neither cast nor receive contact shadows; the character shadow draws theirs. Off, or a failure, records no pass and the image is byte-identical to the path without the option. The Options > Display row, "Contact shadows", sits next to "Shadows" after ambient occlusion and applies at once while the display is open; the key is read when it opens, so a stored change applies on the next display restart like the other Display options.

### `engine.renderer.shadows`

Character shadows project real things onto the scene from the same fixed overhead light as the contact shadows, as two HDR effects of the output chain (the level's shadow on the characters, then the characters' shadow), after the contact shadows and before ambient occlusion, so ambient occlusion and every later effect read the shadowed image. It is a toggle, on by default in Enhanced builds and off in Retail and QOL-off builds. Casters are all faces of the models of the things with the original blob shadow (`SITH_TF_SHADOW`), including the faces turned away from the camera: `rdModel3_DrawMesh` passes every face of such a model in camera space through `std3D_AddShadowCasterPolygon`, before back-face culling and clipping. Things outside the view frustum do not cast yet. Babylon's `shadow::DirectionalShadowMap` fits a 2048 map around them and renders it depth-only from the overhead light, then `postfx::ShadowReceiveEffect` reconstructs each ordinary surface (the normal target's alpha is the ordinary surface tag, class 3) from the depth target, looks it up in the map and darkens it. The shadow is `0.4` strong; its soft edge starts at `0.002` view units and widens by `0.03` per unit behind the caster, fades out between 3 and 6 view units of view distance, fades a receiver `0.3`..`1.0` units behind the map, and is gated by surface luminance over `0.03`..`0.25` so a dim interior takes no hard sun shadow; sky-tagged, water-tagged, empty and the `0`..`0.1` first-person overlay pixels are returned unchanged, as are the HUD, menus and prompts. Characters cast but do not receive the character shadow: the frame's scene draws marked `STD3D_RS_SHADOW_CASTER` are re-drawn against the scene depth into a scene-sized mask, and a caster's own visible pixels keep their exact colour so a hat's shadow does not fall on the face below it. M11.3 adds the level's own static geometry as casters onto the characters: `sithRender_Open` walks the current world's solid surfaces (not sky, water, translucent adjoins or surfaces without geometry), fan-triangulates them into world-space triangles and passes them once through `std3D_SetStaticShadowCasters`, and a second 2048 map with `staticReach` 1.5 view units is fitted around the characters and draws only that set; the reach is a hard limit, so casters beyond it are clipped and only geometry close above the characters counts, and the fit is anchored to the world from the same camera matrix so camera rotation does not move it. Its receive is gentler than the character one, with strength `0.3`, a soft edge from a `0.002`-view-unit minimum penumbra that widens by `0.03` per unit behind the map, a `3`..`6`-view-unit distance fade and a `0.03`..`0.25` luminance gate, and no distance-behind fade because the receivers are the characters themselves, possibly far below a ledge. Only up-facing level surfaces cast: the light is a fixed overhead light and a room's ceiling faces down into the room, so letting it cast would put every indoor character in full shadow, while the top of a ledge or overhang faces up and still casts. Its receive pass runs first with the caster mask in include mode, so the level shadows only the characters and not the world whose lighting is already baked; the character receive then reads its output. Without a camera transform, without casters, or when a map fails, the effects are skipped for that frame and the image is byte-identical. While the option is on the original blob shadow is not drawn; when it is off or could not be set up the blob stays. The Options > Display row, "Shadows", sits next to "Contact shadows" after ambient occlusion and applies at once while the display is open; the key is read when it opens, so a stored change applies on the next display restart like the other Display options.

### `engine.renderer.lightShadows`

Light shadows are the shadows of the dynamic point lights, the lighter and the torches, evaluated in the per-pixel lit shader; they only have an effect while Lighting is Per-pixel. It is a toggle, on by default in Enhanced builds and off in Retail and QOL-off builds. The renderer chooses up to four enabled lights whose reach comes near the focus: a large light close to the focus wins, a light must be matched for `0.2` s of game time before it may take a slot so a short muzzle flash never does, and a slotted light fades over `0.15` s and keeps its slot while it stays ahead. Each chosen light renders its six cube faces into one 512 depth array, drawing the frame's character casters and the level's static triangles within the light's reach; the point lights use every solid level surface, walls included, unlike the overhead level shadows which use only up-facing surfaces; the lit shader samples the faces and shadows that light's contribution on every lit surface. Off, with no camera, no lights, no lit draws or a failed map the command stream is exactly the path without the option. The Options > Display row, "Light shadows", sits after "Contact shadows" next to "Shadows" and applies at once while the display is open; the key is read when it opens, so a stored change applies on the next display restart like the other Display options.

### `engine.renderer.torchShadows`

Torch shadows darken the baked glow of the flames that have no dynamic light, evaluated in the per-pixel lit shader; they only have an effect while Lighting is Per-pixel. The flames are torches, flame bowls, lanterns and lamps: a table of 15 models in the game layer (`sithRenderShadowEmitters`) lists each model's flame offset and strength scale. It is a toggle, on by default in Enhanced builds and off in Retail and QOL-off builds. A listed model that is drawn, enabled, visible and has no dynamic light of its own becomes a shadow emitter when it is within about `3` units of the camera, and up to four emitters and dynamic lights share the same point-shadow slots. An emitter adds no light: it darkens the baked light by up to `50` % of it (scaled per model) where a character blocks it, fading to zero at `1.0` unit. Only characters cast into an emitter's map, not level geometry. Off, or any failure, leaves the command stream exactly as without the option. The Options > Display row, "Torch shadows", sits directly after "Light shadows" and applies at once while the display is open; the key is read when it opens, so a stored change applies on the next display restart like the other Display options. Presentation only: traces are unchanged.

### `engine.renderer.firelight.flicker`

Realistic flicker for the lighter and open flames (torches, bowls and fires with a dynamic light, plus the open-flame shadow emitters). It is a toggle, on by default in Enhanced builds and off in Retail and QOL-off builds. The flicker is a pure function of the thing's signature and the render game time, so it is smooth between ticks and stands still while paused: three smooth value-noise layers at 1.3, 4.1 and 9.7 Hz modulate brightness (`0.6`..`1.12`), a raised-cosine gutter now and then in 2.5 s windows lowers it by `0.15`..`0.3` for `0.25`..`0.5` s, the colour turns redder as brightness falls, the light's radii scale with brightness (`0.85`..`1.05`), and three independent noises move the light by at most `0.003` units so the point-shadow maps move and the shadows breathe. Torches and open flames whose light is baked into the level flicker their shadow-emitter position by twice that offset and their strength by the brightness, clamped to `0`..`1` and at most `1.12` times the unflickered strength, with the reach unchanged; lanterns and lamps are left alone. Only the drawn light or emitter copy changes; the thing's `light`, its position, `SITH_RAND`, scripts and savegames are untouched. The lighter's flame quads also stretch, duck and lean and its glow sprite pulses in step with the light. The Options > Display row, "Flickering firelight", sits directly after "Torch shadows" and applies at once through `sithFirelight_SetEnabled`; the key is read when the display opens. Presentation only: traces are unchanged.

### `engine.renderer.minecarLamps`

The lamps of a running minecar react to its speed, for the player's car and for cars driven by enemies. It is a toggle, on by default in Enhanced builds and off in Retail and QOL-off builds. The level is the car's speed in units per second times `1.12`, clamped to `0`..`1`. From rest to full level the head light's brightness goes from `0.7` to `1.7` times the normal one and its radius from `0.85` to `1.5` times; the red rear light's brightness goes from `0.7` to `1.0` times, its radius from `1.0` to `3.0` times, and its green and blue rise to `0.15` of its red. The rear light's radius stays at `1.0` times while Lighting is Classic, where a larger light would show on whole wall polygons. Above level `0.82` smooth value noise at 5.3 and 12.1 Hz, seeded with the car's signature, fades in a brightness flicker of at most `8` % on the head light and `25` % on the rear light. The factors depend only on the speed, the signature and the render game time, so they stand still while paused. Trucks, jeeps and boulders on tracks are left alone. Only the drawn light copy changes; the car, its lamps, `SITH_RAND`, scripts and savegames are untouched. The Options > Display row, "Minecar lamps", sits directly after "Flickering firelight" and applies at once through `sithMineCarLamps_SetEnabled`; the key is read when the display opens. Presentation only: traces are unchanged.

### `engine.renderer.ssao`

Screen-space ambient occlusion darkens the creases where geometry meets itself, as an HDR effect of the output chain, after the character shadows and before the motion blur. It is `0` Off, `1` Subtle, `2` Normal or `3` Strong; Subtle is the default in Enhanced builds and Off in Retail and QOL-off builds. The classic draws write a constant facing-the-camera normal, so the effect reconstructs view-space positions from the depth target and takes the normal from the neighbouring depths, choosing the smaller-difference neighbour per axis. The depth target holds rdCamera's `sz`: `0.1` at the near plane and `1.0` at the far plane, 1/z-linear in between, because the first-person overlay uses `0`..`0.1`; overlay pixels get no occlusion. `rdCamera`'s fov is the horizontal fov at the 4:3 reference aspect, so the reconstruction derives the vertical tangent from it and the horizontal tangent from the real aspect (Hor+). At half the scene size an 8, 12 or 16 sample normal-oriented hemisphere kernel is gathered with a world-space radius (`0.020`, `0.035`, `0.05`; the game's scale, where Indy is about 0.2 world units tall), a self-occlusion bias and a range check that fades an occluder out by twice the radius so a much nearer surface does not darken the scene behind it, in a fixed 4 x 4 interleaved rotation pattern indexed by the pixel, so there is no time-based noise. A 4 x 4 depth-aware bilateral blur removes the pattern and a scene-sized composite multiplies the HDR scene colour by the occlusion term (intensity `0.65`, `0.8`, `1.0`). Pixels tagged sky or water, and pixels with nothing drawn, are left unchanged, as are the HUD, menus and prompts. `0` skips every pass, so the image is byte-identical to the path without the option. Read when the display opens, so a changed value applies on the next display restart like the other Display options.

### `engine.renderer.motionBlur`

Camera motion blur smears the 3D scene along the camera's screen-space motion, as an HDR effect of the output chain, after the ambient occlusion and before depth of field. It is `0` Off, `1` Subtle, `2` Normal or `3` Strong; Subtle is the default in Enhanced builds and Off in Retail and QOL-off builds. Each rendered frame `sithRender` passes the camera's world transform read-only to `std3D_SetCameraTransform`, and marks a camera cut when the current camera changed, the cutscene camera switched on or off, or a level or save was just loaded. The pass reconstructs each pixel's view-space position from the depth target exactly as the ambient occlusion does (the same projection tangents and the game's `0.1`..`1.0` depth range) and projects it through the previous frame's camera; the screen-space difference is the velocity. Sky pixels at the far plane take part, so a camera rotation blurs the sky. Pixels with nothing drawn (normal-target alpha `0`) and the first-person overlay (`sz < 0.1`) get zero velocity. The velocity is scaled by a shutter fraction of the frame's motion and its length is clamped to a fraction of the output height. A single full-resolution gather of 8, 12 or 16 taps follows the velocity, with shutter fractions `0.5`, `0.65`, `0.8` and maximum lengths of `2%`, `3%`, `4%` of the height; a tap whose depth is much nearer than the centre's is weighted down so a background pixel does not smear over a nearer edge. The effect is skipped, with the previous transform reset, after a camera cut, when the frame's game-time step is zero (paused or a menu), when the camera moved more than 16 world units or turned more than 45 degrees in one frame, and on the first frame after open. `0` skips every pass, so the image is byte-identical to the path without the option. The previous transform is presentation state only and never reaches the simulation. The HUD, menus and prompts are composited after and are never blurred. Read when the display opens, so a changed value applies on the next display restart like the other Display options.

### `engine.renderer.lightShafts`

Light shafts spread the visible sky into screen-space rays, as an HDR effect of the output chain, after depth of field and before the lens flare. It is `0` Off, `1` Subtle, `2` Normal or `3` Strong, with strengths `0`, `0.25`, `0.5` and `0.8`; Subtle is the default in Enhanced builds and Off in Retail and QOL-off builds. The scene's draws tag each face in the normal target's alpha (ordinary `1`, sky `2/3`, water `1/3`). The effect masks the bright sky pixels at half the scene size, reduces the mask's weighted position to a 1 x 1 light position on the GPU without a readback, and radial-blurs the mask toward that position with 40 decaying taps. The result is added to the HDR scene before bloom, at 0.15 strength on sky-tagged pixels so the clouds themselves stay crisp and at full strength over the geometry. When no sky is visible the strength fades to zero over about 0.3 s of game time. `0` skips every pass, so the image is byte-identical to the path without the option. The HUD, menus and prompts are composited after and are never touched. Read when the display opens, so a changed value applies on the next display restart like the other Display options.

### `engine.renderer.lensFlare`

Lens flare adds tinted ghosts and a soft halo around the visible sky, as an HDR effect of the output chain, after the light shafts and before bloom. It is a toggle, on by default in Enhanced builds and off in Retail and QOL-off builds. The effect reuses the light shafts' GPU-reduced 1 x 1 sky centroid and its smoothed visible-sky strength, so nothing is read back to the CPU; when light shafts are off, only the mask and centroid reduction needed for the flare run, not the shaft blur. The ghosts lie along the line from the light through the screen centre, tinted, and both they and the halo scale by the visible-sky strength. The strength pass also averages the light-shaft mask's sky coverage (regardless of brightness) around the centroid and smooths it over about 0.3 s with the strength, so the flare fades out when its centre falls on solid geometry such as rock between two sky openings. When no sky is visible, or the centroid is off screen, nothing is added. Off, or a failure, skips the pass and the image is byte-identical to the path without the option. The HUD, menus and prompts are composited after and are never touched. Read when the display opens, so a changed value applies on the next display restart like the other Display options.

### `engine.renderer.starrySky`

Real stars and now and then a shooting star on the night sky. It is a toggle, on by default in Enhanced builds and off in Retail and QOL-off builds. It works on horizon skies whose material is in a table of night skies (`sithStarrySky`); the game has one, `sea_sky_night_large.mat`. There are `2048` stars with fixed places, four sizes, and slightly different colours; they twinkle a little and fade towards the horizon. A shooting star lives `0.8`..`1.3` s, and two of them start `8`..`18` s apart. Everything is a pure function of a fixed seed and the render game time, so it stands still while paused. The picture of the sky has painted stars of single texels; while the option is on, the sky is drawn with a smoothed 32-bit copy without them, made once per level (`sithSkyPicture`). Stars are drawn only where a face of that sky is seen, behind the level geometry, and the clouds of the sky picture hide them. Their size follows the render height and is at least `1.3` pixels; a star that would be smaller is dimmer instead. While the sky shows stars the depth of field leaves it sharp, clouds included. The Options > Display row, "Starry sky", sits directly after "Lens flare" and applies at once through `sithStarrySky_SetEnabled`; the key is read when the display opens. Off, the picture is the one without the option. Presentation only: traces are unchanged. See [ADR-0049](arc42/09-decisions/ADR-0049-starry-sky.md).

### `engine.renderer.vignette`

The vignette smoothly darkens the corners of the 3D scene, as an output effect on the presented-size image, after sharpening and before the film grain. It is a toggle, off in every build. The radial falloff is aspect-corrected, so the corners of any window shape darken equally, and the centre is left unchanged. Off skips its pass, so the image is byte-identical to the path without the option. The HUD, menus and prompts are never darkened. Read when the display opens.

### `engine.renderer.filmGrain`

Film grain adds subtle luminance noise to the 3D scene, as an output effect on the presented-size image, after the vignette and before the HUD layer composite. It is a toggle, off in every build. The noise is a deterministic hash of the pixel position and a frame counter that advances on game-time frames (never wall-clock time or `rand()`), so a paused game holds the grain still and the same frame produces the same noise. The amplitude is small and weaker in the highlights, and the noise has zero mean. Off skips its pass, so the image is byte-identical to the path without the option. The HUD, menus and prompts are never grained. Read when the display opens.

### `engine.renderer.frameLimit`

Presentation only, with the values V-Sync, 30, 60, 120, 144, 240 or Unlimited = `0`, `30`, `60`, `120`,
`144`, `240` or `-1`; `0` (V-Sync) is the default. A positive value presents immediately with V-Sync off and
waits after each present until the next frame's wall-clock deadline, so the rate is capped without affecting
game time or the simulation. `-1` turns V-Sync off with no cap. The wait is off in headless runs and while a
level loads. The Display row applies at once; any other value falls back to `0`.

### `engine.debug.flightRecorder`

Presentation only, `true` by default in every build and profile. The display keeps the last 300 presented
frames (about two seconds at 150 fps) in a GPU ring sized 480 wide with the presented aspect. Shift+F12
writes a bug report folder, `report-NNN`, under `JONES3D_REPORT_DIR` or, when that variable is unset or
empty, under the screenshots directory. The folder holds the recorder's frames oldest to newest as
`frame-0000.bmp`... plus an `index.txt`, a `report.nds` savegame when saving is allowed, and a `pose.txt`
with the level, game time, player and camera position and direction, sector and fixed tick rate. The
normal F12 screenshot is still written to `<screenshot>.bmp`. It costs a present-sized extra present pass per frame plus one small copy pass,
about 156 MB of video memory for the 480-wide ring at 16:9 (155,520,000 bytes) or 207 MB at 4:3
(207,360,000 bytes), and one presented-size `Bgra8` scratch target (about 8 MB at 1080p). Read when the
display opens.

### `engine.renderer.perPixelLighting`

Presentation only, with the values Classic (`false`) and Per-pixel (`true`, the default in Enhanced); the Retail
profile and QOL-off builds always use Classic. Per-pixel evaluates the camera's dynamic light list per pixel in the lit
fragment shader with N·L and the original radius ramp (full within `maxRadius`, linear to zero at `minRadius`),
and the CPU leaves exactly those lights out of the lit vertex colour so nothing counts twice. World GOURAUD stops
adding `sithRender_BuildDynamicLights` and keeps its baked light; model GOURAUD and DIFFUSE drop the camera-list
lights but keep the per-draw sector light, which is not in the uploaded list. Each lit face carries a flag in the
otherwise unused specular colour. Sprites, particles, polylines, the sky and the HUD stay classic. It needs
`engine.renderer.litFaces.enabled`; with lit faces off it behaves as Classic. The Options > Display **Lighting** row
applies at once.

### `engine.sim.fixedTick`

The fixed simulation tick: `0` (Off) keeps the measured frame time, and `50` (On) runs the simulation at
50 Hz, matching the game's 20 ms physics step. On is the default in Enhanced builds; Retail and QOL-off
builds ignore the key and always use the measured frame time. For compatibility, any other positive value
(an old `30`, `60` or `120`) maps to `50`, and a negative value keeps the build's default. On, the game runs
`sithUpdate` at the fixed step and draws extra frames by interpolating thing positions/orientations, the
camera, puppet animation and the sound listener, while the simulation-facing draw work moves onto the tick.
Options > Gameplay has an Enhanced-only **Simulation tick** toggle (Off/On at 50 Hz); the value is read at
startup, so it applies when the game restarts. A headless `--fixed-tick <hz>` overrides it for a run, and a
headless run stays off when the option is not given.

### `engine.renderer.culling.culledSectorTraversal.mode`

Controls how the renderer walks neighboring sectors outside the current camera-frustum-visible sector set, in order to collect additional things and lights that can still affect what is on screen.

| Value | Meaning | Notes |
| --- | --- | --- |
| `0` | Legacy DFS-like traversal | Original order-dependent single-path sector walk. Can miss sectors reachable through a different or shorter path. |
| `1` | BFS traversal | Level-by-level multi-path traversal. Gives more reliable thing and light collection, but in practice it should be paired with `engine.renderer.culling.culledSectorTraversal.maxThingCollectDistance = 18.0` (180 m). Lower values can cull sectors too aggressively and make sectors in front disappear, for example in the Lagoon level. |

### `sound.swmixer.falloff`

Controls how software-mixed positional sounds lose volume between their minimum and maximum radius.

| Value | Meaning | Notes |
| --- | --- | --- |
| `0` | Linear | Original falloff curve. Volume drops evenly between the minimum and maximum radius. |
| `1` | Exponential | Steeper than linear. Sounds lose volume faster as distance increases. |
| `2` | Logarithmic | Decibel-style falloff. Sounds carry a bit farther before fading to very low volume near the maximum radius. |

## Core and startup options

| Key | Type | Default | Notes |
| --- | --- | --- | --- |
| `version` | string | `1.0.0` | Written automatically when a new config file is created. |
| `installPath` | string | empty | Installation path. One candidate of the startup data search: `--data <dir>`, then this key, then `<user dir>/GameData`, the executable's folder, `<executable folder>/GameData`, then the working directory. The game no longer sets this key; the setup wizard installs into `GameData` instead. On Linux and macOS a Wine `Z:\` path is accepted and resolves from `/`; other drive letters are not. |
| `sourcePath` | string | empty | Source/CD path used when the game requests original data. |
| `devMode` | bool | `false` | Enables developer mode features. |
| `startMode` | int | `2` | Uses the `startMode` enum above. The windowed Babylon build treats a missing value and `2` as `5` (main menu). |
| `log.mode` | int | `0` | Uses the `log.mode` enum above. The [log file](#log-file) is written in every mode. |
| `log.level` | int | `1` | Uses the `log.level` enum above. |

## Controls and gameplay options

| Key | Type | Default | Notes |
| --- | --- | --- | --- |
| `controls.configFile` | string | default scheme | Selected input preset name. A new install is written with the default scheme of the active control styles: `Modern keyboard and gamepad` when either style is Modern, `Keyboard and gamepad` when both are Classic. The Controls menu labels the latter **Classic keyboard and gamepad**, but this key and the scheme file keep the stored name `Keyboard and gamepad`. A remembered value always wins. Usually changed by the Controls tab. |
| `controls.mouse` | bool | `true` (Enhanced), `false` (Retail) | Mouse camera. A new Enhanced install is written with `true`; the Retail profile and non-QOL builds keep the original `false`. The Controls tab's **Mouse camera** row changes it. |
| `engine.input.rumble` | bool | `true` | Gamepad rumble. Presentation only, on by default in both profiles; the Controls screen's Rumble row changes it. |
| `engine.input.invertCameraX` | bool | `false` | QOL builds only: flips left and right on the right stick's camera in the Modern gamepad style. Off by default; a missing key is not written until the player changes the Controls tab's **Invert X axis** row. Not locked in the Retail profile; non-QOL builds ignore it. |
| `engine.input.invertCameraY` | bool | `false` | QOL builds only: flips up and down on the right stick's camera in the Modern gamepad style. Off by default; a missing key is not written until the player changes the Controls tab's **Invert Y axis** row. Not locked in the Retail profile; non-QOL builds ignore it. |
| `engine.input.invertMouseX` | bool | `false` | QOL builds only: flips left and right on the mouse camera in the Modern keyboard & mouse style. Off by default; a missing key is not written until the player changes the Controls tab's **Invert mouse X axis** row. Not locked in the Retail profile; non-QOL builds ignore it. |
| `engine.input.invertMouseY` | bool | `false` | QOL builds only: flips up and down on the mouse camera in the Modern keyboard & mouse style. Off by default; a missing key is not written until the player changes the Controls tab's **Invert mouse Y axis** row. Not locked in the Retail profile; non-QOL builds ignore it. |
| `engine.input.keyboardControlStyle` | string | `modern` | `modern` or `classic`. QOL builds only: the keyboard and mouse camera extras. Classic keeps the camera following Indy, the pre-option keyboard translator (no A/D lateral movement) and the original mouse turn/walk bindings; Modern adds A/D lateral movement and lets the mouse orbit the free camera. A stored value wins; an unknown value falls back to the new default, modern. The Controls tab's **Keyboard & mouse style** row changes it, and picking the built-in Modern scheme moves the row to Modern. Non-QOL builds always use classic and neither read nor write the key. |
| `engine.input.gamepadControlStyle` | string | `modern` | `modern` or `classic`. QOL builds only: the gamepad camera. Modern orbits a free camera with the right stick; Classic keeps the original follow camera. The left stick movement translator runs in both. An unknown value falls back to modern. The Controls tab's **Gamepad style** row changes it. Non-QOL builds always use classic and neither read nor write the key. |
| `engine.input.controlStyle` | string | unset | The old single style, read once for migration and no longer written. `classic` sets both per-device styles to classic; `modern` or an unknown value gives the old defaults, keyboard classic and gamepad modern. Startup writes the new keys only on a new install or after Options writes them, so an existing file with only this key is left alone until the player changes the style. |
| `gameplay.modernDefaultRun` | bool | `true` | Default to Run for the Modern keyboard style only. Makes running the default movement mode with that style, so Left Shift walks slowly instead. A stored value wins and works after a restart; when missing it is on. Classic keyboard, the Retail profile and QOL-off builds never read or write it. The Options > Gameplay row writes it only when the player changes the row. |
| `gameplay.defaultRun` | bool | `false` | Default to Run for the Classic keyboard style, the Retail profile and QOL-off builds, stored as older versions did. A stored value wins and works after a restart; when missing it is off. The Modern keyboard style never reads or writes this key. The Options > Gameplay row writes it only when the player changes the row with Classic active. |
| `gameplay.startLevel` | string | empty | Developer/startup override. |
| `gameplay.difficulty` | int | `5` | Difficulty slider value used by the game. |
| `gameplay.showText` | bool | `false` | Shows spoken subtitle text. |
| `gameplay.showHints` | bool | `false` | Enables overlay-map hints. |
| `gameplay.mapRotation` | bool | `false` | Rotates the overlay map with player facing. |
| `gameplay.lastSaveGame` | string | auto | Last save filename used by the save/load flow. Engine-managed. |
| `gameplay.bloodSplatter` | bool | `true` | Enables the hit blood-splatter effect. |
| `gameplay.quickWhip` | bool | `true` | Simulation. Enhanced only: LB (Modern gamepad), or E in the Modern keyboard style when no action is bound to E, takes the whip in hand instantly anywhere it can be used, then either swings or climbs at a whip target or cracks the whip normally, and switches back to the previous weapon or empty hands when the attack ends. Neither the whip nor the previous weapon plays a draw or holster key. The whip's select key (keyboard `1`) quick-whips only at a target and otherwise selects the whip normally. With the option off the quick-whip keys (LB and E) do nothing. On by default in Enhanced; the Retail profile is locked off. The pending state is not saved, so a save made during a quick whip loads with the whip current. |
| `gameplay.easierMoves` | bool | `true` | Simulation. Enhanced only: pushing and pulling accepts a facing up to 38 degrees off the block (the original 15) while keeping the 0.94 facing dot, and a falling air ledge grab accepts a facing up to about 32 degrees off a ledge (the original 18); when the middle ledge probe misses, probes 0.02 to the left or right may find it and move Indy there; a ground climb-on turns Indy square to the block and moves his start position over its first 0.15 s. On by default in Enhanced; the Retail profile, QOL-off builds and speedrun builds are locked off. A missing key is not written until the option changes in Options. |
| `gameplay.autoGrabLadders` | bool | `true` | Simulation. Enhanced only: Indy grabs a ladder or a climbable wall by himself when he stands, walks or runs on the ground and the movement input points at it, with the same search and conditions as the Jump key (empty hands, facing the wall). A stick grabs at once, but only when it is pushed at least 95 % of its way; keys grab after 0.2 s of game time without a break. The input that grabbed climbs up as long as it stays held, whatever its direction. After he leaves a wall he grabs again only once the input was released or pointed away from it. Climb-ons of 1 m and 2 m still need Jump. On by default in Enhanced; the Retail profile, QOL-off builds and speedrun builds are locked off. A missing key is not written until the option changes in Options. |
| `gameplay.keepPushing` | bool | `true` | Simulation. Enhanced only: while Activate and the direction stay held, the next push or pull of a block starts right after the current one, without the "get into position" animation in between. Every push passes the same checks as the first. Releasing either one finishes the current push and lets go; a blocked, falling, locked or moved block, a cutscene or a death ends it too, and Activate must be released before the next grab. On by default in Enhanced; the Retail profile, QOL-off builds and speedrun builds are locked off. A missing key is not written until the option changes in Options. |
| `gameplay.fasterMoves` | bool | `true` | Simulation. Enhanced only: drawing and putting away any weapon or the lighter, crouching down and standing up play at 1.6 times the original speed, and so do moving sideways and pulling up on a ledge while Indy runs (the same run or walk decision as on a climbing wall; walking keeps the original speed). Releasing the direction stops a sideways step where Indy is, pressing the other one stops first and then moves back, and where there is no ledge at his hands the step goes on. Pressing crouch during the move turns it around from the current pose; standing up still needs the room. Crouch must be released before the next press counts. The quick whip and the crawling speed are unchanged. On by default in Enhanced; the Retail profile, QOL-off builds and speedrun builds are locked off. A missing key is not written until the option changes in Options. |
| `gameplay.weaponWheel` | bool | `true` | Simulation input. Enhanced only. The pad part is active with a gamepad in the Modern gamepad style; the Q keyboard part is active in the Modern keyboard style when no action is bound to Q (a player's own binding wins), and the Health key part is active in the Modern keyboard style without needing Q unbound; both work without a gamepad and with one in either style. With a gamepad in the Modern style, the draw or holster button (Y by default) released within 200 ms draws or holsters at the release, while holding it for 200 ms opens a twelve-place weapon wheel pointed by the left stick and releasing picks the place when it holds an owned and available weapon not already in hand. With the keyboard and mouse in the Modern style, holding Q for 200 ms opens the same wheel on the weapons, pointed by the mouse (a virtual pointer starting at the centre, 160 mouse units are length 1 and its length is limited to 1, Y up positive) and releasing Q picks; a shorter tap of Q draws or holsters at the release, the mouse does not turn the camera while open or for 100 ms after closing, and keyboard movement keeps working. Holding the Health key (any keyboard key bound to `HEALTH`, H by default) for 200 ms opens the wheel on the healing page, also while climbing and while weapons cannot be used, and a shorter tap heals at the release. While a keyboard-opened wheel is open, one mouse wheel notch switches between the weapons and the healing page with a 150 ms lock and centres the pointer; the right mouse button sets or clears the marked healing item on the healing page and mutes the mouse target lock until the button is released once. Three openers own a press until their button is released; the others are ignored meanwhile, and only the owner points the wheel. While the pad part is active and the wheel is open, pressing the pad buttons bound to previous or next weapon (D-pad left or right by default) assigns the marked found weapon to that slot, moving it from the other slot if it was there or freeing the slot if it was already there; assigning does not pick or close the wheel, and a press begun while open does not draw after closing until released and pressed again. While the pad part is active and the wheel is closed, an assigned slot draws its weapon through the same queued select key as a wheel pick, or puts it away through the queued weapon toggle when it is already in hand (waiting up to one second when weapons cannot be used, and the whip is not a quick whip); a free slot, or one whose weapon is not owned or not available, does nothing, and the pad previous/next keys no longer cycle weapons. The D-pad slots, their display, the "Assign using" hint line and the assigned-place button icons belong to the pad part only; with only the keyboard part active they behave as if the wheel were off. On a keyboard-opened wheel the assign line is hidden and, when Q's part is active, the Q icon marks the place of the weapon a tap of Q draws (the wheel weapon in hand, otherwise the machete under water, otherwise the last player weapon the draw key would select); the healing page's set item shows the Health key's icon on a keyboard-opened wheel and the pad health button's icon on a pad-opened one, and each side shows its own buttons' icons on the hint lines. The opener is latched through the closing fade so these icons do not swap during it. The two slots are stored in the save game trailer (see Docs/Formats/NDS-Trailer.md), carry across levels, and stay assigned but shown empty when the weapon is not owned. While a pad-opened wheel is open the left stick does not move Indy (keyboard movement, jumping and the other buttons still work, and the right stick still turns the camera); after closing, movement stays held until the stick has been below 0.3 once or 400 ms of real time pass. A stick already pushed at opening does not point until it returns below 0.5 once or turns more than 20 degrees from its opening direction. On by default in Enhanced; the Retail profile and QOL-off builds are locked off. A missing key is not written until the option changes in Options. |
| `gameplay.weaponWheelSlowMotion` | bool | `true` | Simulation. Enhanced only. While the weapon wheel is open, the fixed simulation tick's clock runs at a quarter of real time, so ticks come four times less often and each tick stays 20 ms of game time. On by default in Enhanced; the Retail profile and QOL-off builds are locked off. A missing key is not written until the option changes in Options. |
| `gameplay.newInventory` | bool | `true` | Presentation and input. Enhanced only. When the weapon wheel option, the fixed tick and this setting are on and the device that pressed the inventory key uses its Modern style (keyboard and gamepad styles are separate), opening the inventory shows the new item row instead of the original menu: one horizontal row of the carried items in the original's order with the selected item centred in a bright frame at 1.25 times the normal cell, the last used item selected, the row sliding under it with a 120 ms ease-out, and cells fading at the left and right edges. Left/Right, A/D, the mouse wheel or the Modern pad's left stick and D-pad move the selection, Enter, keypad Enter, the Activate key or pad A use it, and the inventory key, Escape, the right mouse button, pad B or using an item closes the row, which fades for 150 ms before the original's close end. A click while the row is sliding hits the cell drawn there. The selected item's name sits below its frame, counts sit at the lower right of each cell, blocked items are dimmed and show the game's no-use line below the name. A small panel in the bottom right, opposite the game's own health gauge, shows the game's treasure chest picture, the treasure label with the count and the money in the wheel's palette; an empty row shows "No items". The bottom hint line shows the last used device's icons for move, use and close. The paused picture stays sharp and gets the weapon wheel's backdrop tint scaled by the row's fade. Anything held at opening or when the window regains focus waits for release once before it counts, and input is ignored without focus. All devices work whichever opened it; the modern keyboard/pad parts need their own style, the mouse always works. The row opens with the same pickup wait, thumbnail, map hide, pointer release, pause, menu music and inv_expand.wav as the original and closes with the original's close end; a blocked item stays open with a short menu sound. With any condition off, the original inventory runs unchanged. Options > Gameplay has a New inventory row below the weapon wheel rows, greyed out while the weapon wheel is off or in Retail. On by default in Enhanced; the Retail profile and QOL-off builds are locked off. A missing key is not written until the option changes in Options. |

A connected gamepad is always on and works alongside the keyboard and mouse. The old
`controls.controller` key is ignored when present and removed from the file on the next save.

## Graphics and display options

| Key | Type | Default | Notes |
| --- | --- | --- | --- |
| `graphics.allDevices` | bool | `false` | Show all display devices, including less-preferred ones. |
| `graphics.window` | bool | `false` | Windowed mode toggle. The windowed build also switches it at runtime with Alt+Enter. |
| `graphics.dualMonitor` | bool | `false` | Dual-monitor window mode toggle. |
| `graphics.buffering` | bool | `false` | Buffered display mode toggle. |
| `graphics.mipmapFilter` | int | `2` | Uses the `graphics.mipmapFilter` enum above. A nonzero value also generates a mip chain for world and model textures whose material brings only its top level. |
| `graphics.display` | string | auto | Selected display adapter name. Usually engine-managed. |
| `graphics.device` | string | auto | Selected 3D device name. Usually engine-managed. |
| `graphics.width` | int | desktop width | Requested render width. A new windowed install is written with the current desktop mode's width, so the first run is fullscreen at the display's resolution; headless and Null runs keep `640`. An existing value always wins. |
| `graphics.height` | int | desktop height | Requested render height. A new windowed install is written with the current desktop mode's height; headless and Null runs keep `480`. An existing value always wins. |
| `graphics.bpp` | int | `32` | Requested color depth. |
| `graphics.refreshRate` | int | `60` | Requested refresh rate. If the display doesn't offer that rate, the closest available rate at the configured size and bit depth is used. |
| `graphics.mipmapAutoGen` | bool | `true` | DirectX 9-only setting. The DirectX 9 backend that read it was removed in M6.3; no current backend reads it. |
| `graphics.anisotropicFilter` | int | `8` (Enhanced), `1` (Retail and QOL-off) | Anisotropic filtering level, `1`, `2`, `4`, `8` or `16`, using the enum above (Options > Display, "Anisotropic filtering"). Presentation only; applies to world and model textures, not to the HUD, 2D layer or menus, and is read when the display opens. An old boolean value is accepted as `8`/`1`. |
| `graphics.msaa.enabled` | bool | `true` | DirectX 9-only setting. The DirectX 9 backend that read it was removed in M6.3; no current backend reads it. |
| `graphics.msaa.samples` | int | `16` | DirectX 9-only setting. The DirectX 9 backend that read it was removed in M6.3; no current backend reads it. |

## Renderer, world, and engine options

| Key | Type | Default | Notes |
| --- | --- | --- | --- |
| `engine.renderer.hipoly` | bool | `false` | Loads the high-poly models from `hi3do` (Options > Display, "Hi-poly models"; restart to apply). Off by default: the high-poly Indy model opens gaps at the elbows during the backward step. |
| `engine.renderer.geometry` | int | `4` | Uses the `engine.renderer.geometry` enum above. |
| `engine.renderer.lighting` | int | `3` | Uses the `engine.renderer.lighting` enum above. |
| `engine.renderer.fov` | float | `90` | Player Field of view, horizontal degrees at 4:3, `60` to `110` (Options > Display, "Field of view"). `0` or missing keeps the default. Presentation only; the simulation keeps the default visibility frustum. |
| `engine.sim.fixedTick` | int | `50` (Enhanced), `0` (Retail and QOL-off) | Fixed simulation tick: `0` Off keeps the measured frame time, `50` On runs the simulation at 50 Hz, matching the game's 20 ms physics step. Any other positive value (an old `30`/`60`/`120`) maps to `50`, and a negative value keeps the build's default. Enhanced/QOL builds only: Retail and QOL-off builds ignore the key and always use the measured frame time. On, the game runs `sithUpdate` at the fixed step, draws extra frames by interpolating thing positions/orientations and the camera, and moves the simulation-facing draw work (visibility marks, AI waypoint lasers, polyline updates) onto the tick. Options > Gameplay has an Enhanced-only **Simulation tick** toggle (Off/On at 50 Hz); the value is read at startup, so it applies when the game restarts, not on the next level load. The headless `--fixed-tick <hz>` option overrides it for a run; a headless run without it stays off. |
| `engine.renderer.frameLimit` | int | `0` | Presentation only (Options > Display, "Frame rate limit": V-Sync, 30, 60, 120, 144, 240 or Unlimited = `0`, `30`, `60`, `120`, `144`, `240` or `-1`). `0` presents with V-Sync. A positive value presents immediately (V-Sync off) and waits after each present until the next frame's wall-clock deadline, so the rate is capped without affecting game time or the simulation. `-1` turns V-Sync off with no cap. The wait is off in headless runs and while a level loads, which keeps its fast path. The Display row applies at once; any other value falls back to `0`. |
| `engine.debug.flightRecorder` | bool | `true` | Presentation only. Keeps the last 300 presented frames (about 2 s at 150 fps) in 480-wide `Bgra8` GPU targets and writes them on Shift+F12 into a `report-NNN` bug report folder under `JONES3D_REPORT_DIR` (or the screenshots directory when unset), with a savegame and `pose.txt`; costs one present-sized extra present pass and one copy pass per frame, about 156 MB of video memory for the ring at 16:9 (207 MB at 4:3) plus one presented-size scratch target. Read when the display opens; `false` turns it off. |
| `engine.renderer.fog.enabled` | bool | `true` | Global fog toggle. |
| `engine.renderer.fog.density` | float | `1.0` | Global fog density multiplier. |
| `engine.renderer.culling.pvs.enabled` | bool | `true` | Enables PVS sector culling. |
| `engine.renderer.culling.culledSectorTraversal.mode` | int | `1` | Default build uses BFS. Legacy/QOL-off builds use `0`. |
| `engine.renderer.culling.culledSectorTraversal.maxThingCollectDistance` | float | `18.0` | Default build value. Legacy/QOL-off builds use `8.0`. |
| `engine.renderer.culling.culledSectorTraversal.maxLightCollectDistance` | float | `18.0` | Default build value. Legacy/QOL-off builds use `8.0`. |
| `engine.renderer.litFaces.enabled` | bool | `true` | Presentation only, in every build and both profiles. On: world surfaces and models reach the renderer as lit faces, with view-space positions and normals (smoothed across level edges under 45 degrees), which fill the normal target for later per-pixel passes; the colour is the same as off. Off: the classic path, exactly as before (classic draws only). Sky, sprites, particles, polylines, shadows and the HUD are always classic. Read when the display opens. |
| `engine.renderer.perPixelLighting` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Lighting": Classic or Per-pixel); Classic is the only value in the Retail profile and QOL-off builds. Per-pixel evaluates the camera's dynamic light list per pixel in `std3d_lit.frag.hlsl` with N·L and the original `minRadius`/`maxRadius` ramp, and the CPU leaves those lights out of the lit vertex colour (world GOURAUD drops `sithRender_BuildDynamicLights`; model GOURAUD/DIFFUSE drop the camera-list lights but keep the per-draw sector light). Needs `engine.renderer.litFaces.enabled`; with lit faces off it behaves as Classic. Sprites, particles, polylines and the sky stay classic. The Options row applies at once; `JonesDisplay_Open` reads it too. |
| `engine.renderer.renderScale` | float | `1.0` | Presentation only. The internal resolution of the 3D scene as a multiple of the game's video mode, clamped to `0.5`..`2.0` and to the device's texture limit (Options > Display, "Render scale": 50, 67, 75, 100, 125, 150 or 200%). Above 100% supersamples the scene; the final tone-map pass resolves it to the presented size with linear filtering. The video mode, screen coordinates, the 2D/movie layer's image and save thumbnails stay display-sized, and menus stay at the window's native resolution; the gameplay HUD is drawn into its own display-sized layer and composited after the output chain, so it stays sharp at any scale. Read when the display opens, so a changed value applies on the next display restart like the other Display options. |
| `engine.renderer.antiAliasing` | int | `1` (Enhanced), `0` (Retail and QOL-off) | Presentation only (Options > Display, "Anti-aliasing": Off or SMAA). `1` runs SMAA 1x on the tone-mapped 3D scene at the presented resolution, smoothing its edges; the HUD, menus and prompts are unchanged. `0` presents the plain tone-mapped image, byte-identical to before the option existed. Read when the display opens, so a changed value applies on the next display restart like the other Display options. |
| `engine.renderer.sharpening` | float | `0.3` (Enhanced), `0` (Retail and QOL-off) | Presentation only (Options > Display, "Sharpening": Off, Subtle, Normal or Strong = `0`, `0.3`, `0.5`, `0.8`; clamped to `0`..`1`). One contrast-adaptive sharpening pass (AMD FidelityFX CAS, sharpen-only) on the presented-size 3D image, after SMAA or the tone map and before the HUD layer composite. It restores detail lost to a render scale below 100% and the softening of SMAA; the HUD, menus and prompts are unchanged. `0` skips the pass, so the image is byte-identical to the path without the option. Read when the display opens, so a changed value applies on the next display restart like the other Display options. |
| `engine.renderer.bloom` | int | `1` (Enhanced), `0` (Retail and QOL-off) | Presentation only (Options > Display, "Bloom": Off, Subtle, Normal or Strong = `0`, `1`, `2`, `3`, with strengths `0`, `0.15`, `0.3`, `0.5`). An HDR effect of the output chain, the last one before the tone map: a half-size soft-knee luminance prefilter (threshold `0.6`, knee `0.3`), a downsample chain to 1/32 of the scene, additive tent upsamples back to 1/2, and a composite that adds the result times the strength to the scene. The scene is display-referred, so the soft knee lets bright values below 1.0 glow. The HUD layer, menus and prompts come after and are unchanged. `0` skips the effect, so the image is byte-identical to the path without the option. Read when the display opens, so a changed value applies on the next display restart like the other Display options. |
| `engine.renderer.lightShafts` | int | `1` (Enhanced), `0` (Retail and QOL-off) | Presentation only (Options > Display, "Light shafts": Off, Subtle, Normal or Strong = `0`, `1`, `2`, `3`, with strengths `0`, `0.25`, `0.5`, `0.8`). An HDR effect of the output chain, after depth of field and before the lens flare: the normal target's alpha tags each face (ordinary `1`, sky `2/3`, water `1/3`), a half-size mask keeps the bright sky pixels, a GPU reduce chain gives the 1 x 1 luminance-weighted light position, and a 40-tap decaying radial blur of the mask is added to the HDR scene. The strength fades over about 0.3 s of game time when no sky is visible. The HUD, menus and prompts come after and are unchanged. `0` skips every pass, so the image is byte-identical to the path without the option. Read when the display opens, so a changed value applies on the next display restart like the other Display options. |
| `engine.renderer.lensFlare` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Lens flare"). An HDR effect of the output chain, after the light shafts and before bloom: it reuses the light shafts' 1 x 1 sky centroid and smoothed strength (the mask and centroid reduction also run when shafts are off, never the shaft blur) and adds tinted ghosts along the light-to-centre line plus a soft halo, scaled by the visible-sky strength. No sky visible or an off-screen centroid adds nothing. The HUD, menus and prompts are untouched. `false` skips the pass, so the image is byte-identical to the path without the option. Read when the display opens. |
| `engine.renderer.starrySky` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Starry sky"). On: horizon skies with a night sky material (`sea_sky_night_large.mat`) show `2048` twinkling stars and a shooting star every `8`..`18` s, behind the level geometry and the clouds of the sky picture, from a fixed seed and the render game time. The sky is drawn with a smoothed copy of its picture without the painted stars, and the depth of field leaves it sharp. The simulation, `SITH_RAND` and savegames are untouched. Off, the picture is the one without the option. The row sits directly after "Lens flare" and applies at once; the key is read when the display opens. |
| `engine.renderer.vignette` | bool | `false` | Presentation only (Options > Display, "Vignette"). An output effect at the presented size, after sharpening and before the film grain: a smooth, aspect-corrected radial darkening of the corners, with the centre unchanged. The HUD, menus and prompts are untouched. `false` skips its pass, so the image is byte-identical to the path without the option. Read when the display opens. |
| `engine.renderer.filmGrain` | bool | `false` | Presentation only (Options > Display, "Film grain"). An output effect at the presented size, after the vignette and before the HUD layer composite: deterministic luminance noise from a hash of the pixel and a game-time frame counter, weaker in the highlights and with zero mean. The HUD, menus and prompts are untouched. `false` skips its pass, so the image is byte-identical to the path without the option. Read when the display opens. |
| `engine.renderer.water.ripples` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Water ripples"). The output chain's first HDR effect, before the contact shadows: on water-tagged pixels the HDR scene is sampled at a small offset from two scrolling sine layers, with a faint view-dependent highlight added; the phase follows the frame's game time, so it pauses with the game. The offset is a constant fraction of the output height; an offset sample that takes in a pixel that is not water falls back to the unoffset sample. Other pixels are copied unchanged. The HUD, menus and prompts are untouched. `false` skips the effect, so the image is byte-identical to the path without the option. Read when the display opens. |
| `engine.renderer.particles.enhanced` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Enhanced particles"). Draws the template families with a style (snow, sparks, embers, plumes, spray, mist, bubbles, dust, shards, leaves, magic and fountains) as separate per-particle camera-facing alpha flakes with their own size, colour and alpha curves; big explosions also add a short ring of ember particles that expands to about 1.5 times the blast range, unless the explosion is underwater. Every other cloud and everything with the option off draws exactly as before, and the simulation (random calls, radius, orientation, vertex count, flags and savegames) is unchanged. The Options row applies at once; the key is read when the display opens. |
| `engine.renderer.contactShadows` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Contact shadows"). An HDR effect of the output chain, after the water ripples and before the character shadows, so ambient occlusion and every later effect read the shadowed image: Babylon's postfx `ContactShadowEffect` (ADR-0043) marches a short ray through the depth target toward one fixed overhead light (35 degrees from vertical, 30 degrees in azimuth in the Z-up world, converted to the shader camera's view space from the transform `std3D_SetCameraTransform` supplies; without a camera transform the effect is skipped). Only ordinary surfaces receive (the normal target's alpha is the ordinary surface tag, class 3); the shadow is `0.5` strong, its ray reaches `0.04` view units with a `0.02`-unit sample thickness, and it fades out between 2 and 4 view units of view distance. Sky-tagged, water-tagged, empty and the `0`..`0.1` first-person overlay pixels are unchanged, as are the HUD, menus and prompts. With character shadows on, characters neither cast nor receive contact shadows; the character shadow draws theirs. `false` skips the pass, so the image is byte-identical to the path without the option. The Options > Display row applies at once while the display is open; the key is read when it opens. |
| `engine.renderer.shadows` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Shadows"). Two HDR effects of the output chain (the level's shadow on the characters, then the characters' shadow), after the contact shadows and before ambient occlusion, so ambient occlusion and every later effect read the shadowed image: casters are all faces of the models of the things with the original blob shadow (`SITH_TF_SHADOW`), including the faces turned away from the camera, which `rdModel3_DrawMesh` passes in camera space through `std3D_AddShadowCasterPolygon` before back-face culling and clipping (things outside the view frustum do not cast yet). Babylon's `shadow::DirectionalShadowMap` renders them depth-only from the M11.1 fixed overhead light into a 2048 map, and `postfx::ShadowReceiveEffect` darkens the ordinary surfaces (the normal target's alpha is the ordinary surface tag, class 3) whose path to the light is blocked. The shadow is `0.4` strong; its soft edge starts at `0.002` view units and widens by `0.03` per unit behind the caster, fades out between 3 and 6 view units of view distance, fades a receiver `0.3`..`1.0` units behind the map, and is gated by surface luminance over `0.03`..`0.25` so a dim interior takes no hard sun shadow. Characters cast but do not receive the character shadow: the scene draws marked `STD3D_RS_SHADOW_CASTER` are re-drawn against the scene depth into a scene-sized mask, so a caster's own visible pixels keep their exact colour. M11.3 gives the level's solid surfaces a second 2048 map, fitted around the characters and drawn only with the static set uploaded once per level through `std3D_SetStaticShadowCasters`. Its `staticReach` 1.5 view units is a hard limit, so casters beyond it are clipped and only geometry close above the characters counts, and the fit is anchored to the world from the same camera matrix so camera rotation does not move it. Its receive pass uses the same mask in include mode, so the level geometry shadows the characters and nothing else; it is gentler than the character shadow, with strength `0.3`, a soft edge from a `0.002`-view-unit minimum penumbra that widens by `0.03` per unit behind the map, a `3`..`6`-view-unit distance fade and a `0.03`..`0.25` luminance gate, and no distance-behind fade because the receivers are the characters themselves, possibly far below a ledge. Only up-facing level surfaces cast: the light is a fixed overhead light and a room's ceiling faces down into the room, so letting it cast would put every indoor character in full shadow, while the top of a ledge or overhang faces up and still casts. Sky-tagged, water-tagged, empty and the `0`..`0.1` first-person overlay pixels are unchanged, as are the HUD, menus and prompts. Without a camera transform, without casters or on a failed map the effects are skipped and the image is byte-identical. While it is on the original blob shadow is not drawn; when it is off or could not be set up the blob stays. The Options > Display row applies at once while the display is open; the key is read when it opens. |
| `engine.renderer.lightShadows` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Light shadows"). Up to four enabled dynamic lights near the focus render six cube faces each into one 512 depth array, drawing the frame's character casters and the level's static triangles within each light's reach (every solid level surface, walls included, unlike the overhead level shadows which use only up-facing ones); the per-pixel lit shader samples the faces and shadows those lights' contributions. Only has an effect while Lighting is Per-pixel. A light must be near the focus for `0.2` s of game time to take a slot, a muzzle flash does not, and the slots fade over `0.15` s with hysteresis. Off, with no camera, no lights, no lit draws or a failed map the command stream is exactly the path without the option. The Options > Display row applies at once while the display is open; the key is read when it opens. |
| `engine.renderer.torchShadows` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Torch shadows"). Flames without a dynamic light (torches, flame bowls, lanterns, lamps; a table of 15 models) become shadow emitters within about `3` units of the camera, and up to four emitters and dynamic lights share the same point-shadow slots. An emitter adds no light and darkens the baked light by up to `50` % of it (scaled per model) where a character blocks it, fading to zero at `1.0` unit; only characters cast, no level geometry. Only has an effect while Lighting is Per-pixel. Off, or any failure, leaves the command stream exactly as without the option. The Options > Display row applies at once while the display is open; the key is read when it opens. |
| `engine.renderer.firelight.flicker` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Flickering firelight"). The lighter (`zippo_glow`) and open flames (the torch, bowl and fire models; not lanterns or lamps) flicker from smooth value noise and occasional gutters keyed on the thing's signature and the render game time: brightness `0.6`..`1.12`, a redder tint when dimmer, radii scaled `0.85`..`1.05` and a position offset of at most `0.003` units so shadows breathe. Open flames without a dynamic light flicker their shadow-emitter position by twice the offset and strength by brightness (clamped to `0`..`1` and at most `1.12` times the unflickered strength), reach unchanged. The thing's `light`, position, `SITH_RAND`, scripts and savegames are untouched. The lighter's flame quads also stretch, duck and lean and its glow sprite pulses in step with the light. The Options > Display row sits directly after "Torch shadows" and applies at once; the key is read when the display opens. |
| `engine.renderer.minecarLamps` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Minecar lamps"). The head light and the red rear light of a minecar, the player's or an enemy's, follow its speed (level = units per second times `1.12`, clamped to `0`..`1`): head light brightness `0.7`..`1.7` and radius `0.85`..`1.5` times the normal one; rear light brightness `0.7`..`1.0`, radius `1.0`..`3.0` (always `1.0` while Lighting is Classic) and green and blue up to `0.15` of its red. Above level `0.82` the brightness flickers by at most `8` % (head) and `25` % (rear). The car, its lamps, `SITH_RAND`, scripts and savegames are untouched. The Options > Display row sits directly after "Flickering firelight" and applies at once; the key is read when the display opens. |
| `engine.renderer.ssao` | int | `1` (Enhanced), `0` (Retail and QOL-off) | Presentation only (Options > Display, "Ambient occlusion": Off, Subtle, Normal or Strong = `0`, `1`, `2`, `3`). An HDR effect of the output chain, after the character shadows and before the motion blur: view-space positions are reconstructed from the depth target (rdCamera's `sz` is `0.1` at the near plane and `1.0` at the far plane, 1/z-linear; the `0`..`0.1` overlay range gets no occlusion) with the fov scaled from the 4:3 reference aspect to the real aspect (Hor+), and normals come from the neighbouring depths (the classic draws write a constant normal). An 8, 12 or 16 sample normal-oriented hemisphere kernel is gathered at half the scene size in a fixed 4 x 4 interleaved rotation pattern with a world-space radius of `0.020`, `0.035` or `0.05` (the game's scale, where Indy is about 0.2 world units tall), a bias and a range check that fades to zero by twice the radius, and a depth-aware 4 x 4 blur feeds a scene-sized composite that multiplies the HDR colour by the occlusion term (intensity `0.65`, `0.8`, `1.0`). Sky, water, overlay and empty pixels are left unchanged, as are the HUD, menus and prompts. `0` skips every pass, so the image is byte-identical to the path without the option. Read when the display opens, so a changed value applies on the next display restart like the other Display options. |
| `engine.renderer.motionBlur` | int | `1` (Enhanced), `0` (Retail and QOL-off) | Presentation only (Options > Display, "Motion blur": Off, Subtle, Normal or Strong = `0`, `1`, `2`, `3`, with 8, 12 or 16 taps, shutter fractions `0.5`, `0.65`, `0.8` and maximum lengths `2%`, `3%`, `4%` of the output height). An HDR effect of the output chain, after ambient occlusion and before depth of field: `sithRender` passes the camera's world transform each frame with `std3D_SetCameraTransform`, the pass reconstructs view-space positions from the depth target (the same `0.1`..`1.0` range and projection tangents as ambient occlusion), reprojects them through the previous frame's camera and gathers the HDR scene along the velocity. Sky pixels take part; nothing drawn and the `0`..`0.1` first-person overlay stay still. A camera cut, a zero game-time step, a move over 16 world units or a turn over 45 degrees in one frame resets the history and skips the effect, as does the first frame after open. The HUD, menus and prompts are unchanged. `0` skips every pass, so the image is byte-identical to the path without the option. Read when the display opens. |
| `engine.renderer.dof.cutscenes` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Depth of field (cutscenes)"). On: cutscene cameras soften the scene both nearer and farther than the focus. The HUD, menus and prompts are unchanged. Off skips this mode; with both depth-of-field modes off the effect is skipped and the image is byte-identical. Read when the display opens. |
| `engine.renderer.dof.gameplay` | bool | `true` (Enhanced), `false` (Retail and QOL-off) | Presentation only (Options > Display, "Depth of field (gameplay)"). On: the gameplay cameras soften only the far background, starting at six times the focus distance and at least 1.5 world units away, so Indy, the foreground and nearby geometry stay sharp. Off skips this mode. Read when the display opens. |
| `engine.renderer.dof.strength` | float | `1.0` | Presentation only. The depth-of-field gather radius scale, clamped to `0.5`..`2.0`; `1.0` is the default. There is no Options row; the two toggles above control the effect. Read when the display opens. |
| `engine.renderer.toneMapping` | int | `1` (Enhanced), `0` (Retail and QOL-off) | Presentation only (Options > Display, "Tone mapping": Clamp, Neutral or Filmic = `0`, `1`, `2`). The curve the final pass applies after multiplying exposure: `0` clamps each channel to `0`..`1` (byte-identical to the pre-M9.10 defaults), `1` is Khronos PBR Neutral (highlights compress and desaturate, midtones stay nearly unchanged), `2` is the Narkowicz 2015 ACES fitted curve. There is no transfer function, so the output gamma is unchanged. Read when the display opens. |
| `engine.renderer.exposure` | float | `1.0` | Presentation only (Options > Display, "Exposure": `0.5`..`2.0` in steps of `0.1`; clamped). Multiplies the scene color before the tone-map operator; `1.0` leaves it unchanged. Read when the display opens, so a changed value applies on the next display restart like the other Display options. |
| `engine.renderer.colorGrading` | int | `0` | Presentation only, in every build and both profiles (Options > Display, "Colour grading": Neutral, Warm, Cool, Adventure, Vivid or Muted = `0`..`5`). A subtle colour preset applied in the final tone-map pass after the operator and before brightness, from a 32^3 lookup table generated in code at startup and stored as a 1024 x 32 `Rgba8` strip of 32 slices. Neutral (`0`) skips the lookup, so the presented image is byte-identical to before the option existed. The HUD, menus and prompts come after the pass and are unchanged. Read when the display opens, so a changed value applies on the next display restart like the other Display options. |
| `engine.renderer.brightness` | float | `1.0` | Presentation only. The calibration gamma the final tone-map pass applies after the operator: `pow(saturate(x), 1 / brightness)`, clamped to `0.6`..`1.8`. `1.0` is the identity and skips the pow, so the presented image is byte-identical to before the option existed. On the first windowed start, when the key is missing from `Jones.cfg`, the brightness calibration screen runs after the setup wizard and before the main menu; later, Options > Display > "Brightness..." opens it. The screen writes the key on OK and on Back, like the other Options changes. Read when the display opens, so a hand-edited value applies on the next display restart; the calibration screen also applies it to the open frame owner at once. |
| `engine.renderer.texturePixelated` | bool | `false` | Presentation only (Options > Display, "Crisp pixels"). On: world and model textures use nearest minification and magnification, for the original sharp, blocky look; the mip filter is still the one `graphics.mipmapFilter` selects. Off: linear filtering where the game asks for it. The HUD, 2D layer and menus are unchanged. Read when the display opens. |
| `engine.renderer.vfx.weapon.fireFlash.enabled` | bool | `true` | Default build value. Legacy/QOL-off builds use `false`. |
| `engine.renderer.vfx.weapon.fireFlash.ambientThreshold` | float | `0.65` | Ambient-light threshold for projectile fire flash effects. |
| `engine.world.static.materials.extraCapacity` | int | `32` | Extra buffer space for static world materials. |
| `engine.world.cnd.materials.loadExternal` | bool | `true` | If enabled, the engine first tries to load a matching external material from `mat\\<name>` instead of using the material data embedded in the CND. Falls back to the CND copy if no external file is found or loading fails. |
| `engine.world.cnd.keyframes.loadExternal` | bool | `true` | If enabled, the engine first tries to load a matching external keyframe from `3do\\key\\<name>` instead of using the keyframe data embedded in the CND. Falls back to the CND copy if no external file is found or loading fails. |
| `engine.world.normal.things.extraCapacity` | int | `256` | QOL builds only. Extra buffer space for normal world things. |
| `engine.world.static.sprites.extraCapacity` | int | `128` | QOL builds only. Extra buffer space for static world sprites. |

For these CND `*.loadExternal` options, `external` means loose files on disk that override the matching data packed into the world CND. This is mainly useful for modding, testing, or replacing materials and animation keyframes without rebuilding the CND itself.

Player physics always runs at the original 50 Hz step. The obsolete `engine.physics.fixedTimestep` key is ignored if present.

## Audio options

| Key | Type | Default | Notes |
| --- | --- | --- | --- |
| `sound.hw` | bool | `false` | Enables hardware 3D sound when available. |
| `sound.reverse` | bool | `false` | Reverses left/right sound channels. |
| `sound.volume` | float | `1.0` | Master sound volume. |
| `sound.swmixer.falloff` | int | `2` | Default build uses logarithmic falloff. Legacy/QOL-off builds use `0`. |
| `engine.audio.outputDevice` | string | empty | Presentation only, in every build and both profiles. The opaque id of the sound output device, as listed by the device selection. Empty selects the system default. Read with the other sound settings when sound opens; a device that is missing at startup falls back to the default and is used again when it returns. The settings screen writes this key when the choice changes. |

## Reticle options

| Key | Type | Default | Notes |
| --- | --- | --- | --- |
| `ui.hud.reticle.enabled` | bool | `true` | Master auto-aim reticle toggle. |
| `ui.hud.reticle.radius` | float | `50.0` | Base reticle radius. |
| `ui.hud.reticle.arrowSize` | float | `11.0` | Arrow size. |
| `ui.hud.reticle.arrowWidthScale` | float | `2.5` | Arrow width multiplier. |
| `ui.hud.reticle.lockScale` | float | `2.5` | Start scale for lock-in animation. |
| `ui.hud.reticle.lockAnimationDuration` | float | `0.3` | Lock animation duration in seconds. |
| `ui.hud.reticle.unlockScale` | float | `1.5` | End scale for unlock animation. |
| `ui.hud.reticle.unlockAnimationDuration` | float | `0.2` | Unlock animation duration in seconds. |
| `ui.hud.reticle.rotationSpeed` | float | `45.0` | Degrees per second. |
| `ui.hud.reticle.pulseMagnitude` | float | `0.45` | Pulse animation amount. |
| `ui.hud.reticle.color` | color string | engine default | Hex color in `#RRGGBBAA` format. |
| `ui.hud.reticle.distanceScaling` | bool | unused | Declared in code but currently not read. |
| `ui.hud.reticle.minDistance` | float | `0.1` | Distance where the reticle is largest. |
| `ui.hud.reticle.maxDistance` | float | `2.18` | Distance where the reticle is smallest. |
| `ui.hud.reticle.minDistanceScale` | float | `2.5` | Scale multiplier at minimum distance. |
| `ui.hud.reticle.maxDistanceScale` | float | `0.45` | Scale multiplier at maximum distance. |

## Menu and HUD options

These are mostly advanced UI tuning keys. The engine writes them out automatically when they are first touched.

| Key | Type | Default | Notes |
| --- | --- | --- | --- |
| `ui.language` | string | `auto` | Windowed Babylon build only. Language of the menus: `en` English, `de` German, `auto` follows the game data (German with a German release, else English). An unknown value warns and acts as `auto`. Read when the menus first open and whenever the option changes. Options > Gameplay has the **Menu language** row. |
| `ui.menu.item.scale` | float | `0.6` | Inventory/menu item scale. |
| `ui.menu.item.textPosY` | float | `-13.0` | Default build value. Legacy/QOL-off builds use `70.0`. |
| `ui.menu.item.textSize` | float | `11.0` | Default build value. Legacy/QOL-off builds use `14.0`. |
| `ui.menu.item.font` | string | `mat\\jonesComic Sans MS14.gcf` | Menu item font resource. |
| `ui.menu.item.moveDuration` | int | `250` | Menu item move duration in milliseconds. |
| `ui.menu.column.height` | float | `0.23` | Default build value. Legacy/QOL-off builds use about `0.195`. |
| `ui.menu.column.spacing` | float | `0.045` | Default build value. Legacy/QOL-off builds use about `0.065`. |
| `ui.menu.column.horizontalSpacing` | float | `0.065` | Horizontal spacing between menu columns. |
| `ui.menu.column.expandDuration` | int | `50` | Default build value. Legacy/QOL-off builds use `100`. |
| `ui.menu.column.collapseDuration` | int | `50` | Default build value. Legacy/QOL-off builds use `100`. |
| `ui.menu.openStartSlideDuration` | int | `100` | Menu open pre-slide duration in milliseconds. |
| `ui.menu.openSlideDuration` | int | `100` | Menu open slide duration in milliseconds. |
| `ui.menu.closeStartSlideDuration` | int | `50` | Menu close pre-slide duration in milliseconds. |
| `ui.menu.closeSlideDuration` | int | `50` | Menu close slide duration in milliseconds. |
| `ui.menu.music.enabled` | bool | `true` | Inventory/menu ambient music toggle. |
| `ui.menu.music.music` | string | `mus_gen_maploadloop.wav` | Menu music filename. Exact key name is legacy. |
| `ui.menu.music.file` | float | `0.55` | Menu music volume. Exact key name is legacy. |
| `ui.menu.music.fade` | float | `0.75` | Menu music fade duration in seconds. |
| `engine.ui.hud.systemIcons` | bool | `false` | Presentation only, both profiles. False (the default) hides the HUD menu's Statistics, Save, Load, Settings and Exit items: the pause menu on Escape or gamepad Start replaces them and still offers all of them. True brings the system items back into the HUD menu. |
| `ui.hud.interactionPrompts` | bool | `true` | Presentation only. Draws the bound key icon and **Use**, **Pick up**, **Drive**, **Push**, **Pull**, **Push \| Pull**, **Climb up** or **Climb** at the bottom centre when a press would interact. The icon follows the action the press reads (Activate, Jump or Forward). **Drive** appears only where the boarding press would enter a jeep or minecar. On by default in Enhanced; the Retail profile is locked off. A missing key is not written until the option changes in Options. |
| `ui.hud.dpadDisplay` | string | `fade` | Presentation only. With a gamepad in the Modern style, draws a cross of five slots at the bottom right showing what Indy has and what the D-pad quick buttons do: lighter, health item with its count, the left and right weapon slots, and the weapon in hand. An item or weapon the game temporarily disabled (while climbing, swinging on the whip or swimming) still looks normal, while presses still cannot use it. An item not owned is empty, an owned weapon not marked available is dimmed, and the weapon in hand is not dimmed. While the weapon wheel feature is active the left and right slots show the assigned weapon (empty when free or not owned, dimmed when owned but not available, not dimmed when in hand); otherwise they show the previous and next weapon as before, held while the weapons are disabled except on the first snapshot after a reset and after a snapshot from the assigned slots. Values are `off`, `fade` and `always`; an unknown value uses the default. Fade shows the cross at full strength for 3000 ms after a change or a D-pad press, dims it over 500 ms to the health indicator's resting level and keeps it there (a rest level of 0 vanishes as before), and fades it back to full over 120 ms on a change or press; a value changed while hidden fades in from 0, and the display follows the health indicator's alpha as it changes. It also hides whenever the game hides its own HUD, such as during cutscenes, menus, the item popup, level-start fades or with the console's `hud off`, and in jeeps, rafts and minecars; ordinary moves that disable the controls, such as climbing, whip swinging, picking up and pushing, do not hide it. On by default in Enhanced; the Retail profile and QOL-off builds are locked to `off`. A missing key is not written until the option changes in Options. |
| `ui.hud.itemChanged.showDuration` | int | `2000` | Item-change popup duration in milliseconds. |
| `ui.hud.itemChanged.slideEaseInRate` | float | `4000.0` | Slide ease-in rate. |
| `ui.hud.itemChanged.slideSpeedRate` | int | `3` | Slide speed multiplier. |
| `ui.hud.indicators.health.size` | float | `60.0` | Health indicator size. |
| `ui.hud.indicators.health.posX` | float | `0.041379310` | Health indicator X position. |
| `ui.hud.indicators.health.posY` | float | `0.942857142` | Health indicator Y position. |
| `ui.hud.indicators.health.fade` | float | `0.65` | Default build value. Legacy/QOL-off builds use `0.2`. |
| `ui.hud.indicators.health.fadeTime` | int | `3000` | Health indicator fade time in milliseconds. |
| `ui.hud.indicators.health.textures.base` | string | `hud_health_base.mat` | Base health indicator material. |
| `ui.hud.indicators.health.textures.overlay` | string | `hud_health_overlay.mat` | Health overlay material. |
| `ui.hud.indicators.health.textures.overlayHit` | string | `hud_health_overlay_hit.mat` | Hit overlay material. |
| `ui.hud.indicators.health.textures.overlayPoisoned` | string | `hud_health_overlay_skull.mat` | Poisoned overlay material. |
| `ui.hud.indicators.health.colors.full` | color string | engine default | Hex RGB color serialized by the engine. |
| `ui.hud.indicators.health.colors.medium` | color string | engine default | Hex RGB color serialized by the engine. |
| `ui.hud.indicators.health.colors.low` | color string | engine default | Hex RGB color serialized by the engine. |
| `ui.hud.indicators.health.colors.critical` | color string | engine default | Hex RGB color serialized by the engine. |
| `ui.hud.indicators.endurance.size` | float | `32.0` | Default build value. Legacy/QOL-off builds use `60.0`. |
| `ui.hud.indicators.endurance.posX` | float | `0.102` | Default build value. Legacy/QOL-off builds use about `0.9586206896551`. |
| `ui.hud.indicators.endurance.posY` | float | `0.95` | Default build value. Legacy/QOL-off builds use about `0.942857142`. |
| `ui.hud.indicators.endurance.fade` | float | `0.70` | Default build value. Legacy/QOL-off builds use `0.2`. |
| `ui.hud.indicators.endurance.fadeTime` | int | `3000` | Endurance indicator fade time in milliseconds. |
| `ui.hud.indicators.endurance.textures.overlay` | string | `hud_breath_overlay.mat` | Endurance overlay material. |
| `ui.hud.indicators.endurance.colors.oxygen` | color string | engine default | Hex RGB color serialized by the engine. |
| `ui.hud.indicators.endurance.colors.raft` | color string | engine default | Hex RGB color serialized by the engine. |
| `ui.hud.indicators.endurance.colors.impEnergy` | color string | engine default | Hex RGB color serialized by the engine. |

## Notes

- `Jones.cfg` is the correct filename. The engine opens `Jones.cfg`, not `Jones3D.cfg`.
- Keys under `graphics.display`, `graphics.device`, resolution, refresh rate, and several UI sections are often rewritten by the in-game configuration dialogs.
- DirectX 9-only settings such as MSAA, anisotropic filtering, and automatic mipmap generation were used by the removed DirectX 9 backend. The keys stay in the file; no current backend reads them.
- A few defaults depend on whether the build was compiled with `JONES3D_QOL_IMPROVEMENTS=ON`.
