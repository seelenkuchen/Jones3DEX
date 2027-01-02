## Jones3D EX (unreleased)
  - Added: Indy grabs ladders and climbable walls by himself when he walks straight into them (Options >
    Gameplay, Auto-grab ladders, #67). A fully pushed stick grabs at once, keys after a moment; Jump still works.
  - Added: Indy keeps pushing or pulling a block without a pause while Activate and the direction stay held
    (Options > Gameplay, Keep pushing blocks, #67).
  - Added: Faster moves (Options > Gameplay, #66). Indy draws and puts away weapons and the lighter, crouches and
    stands up faster, and moves and pulls himself up on ledges faster while running. Pressing crouch again turns
    the move around halfway, and on a ledge he stops as soon as the direction is released.
  - Fixed: the game ignored the `--data <folder>` start option and opened the setup window, even when the folder
    held the game files. `--data` or `--load` without a value now ends with an error message.
  - Fixed: the D-pad display and the button prompts no longer stay on the map while a level or a save loads.
  - Fixed: when something behind Indy cut a push or pull short, the block lost its collision and Indy could walk
    through it.
  - Known issue: the ship level (Pudovkin) and the Aetherium level can crash on Linux systems without a working
    graphics driver, where the software driver (lavapipe) is used. Real graphics cards are not expected to be
    affected.

## Jones3D EX 0.11.0
  - Added: a new inventory row (Options > Gameplay, New inventory, #65). With the weapon wheel option and
    Modern controls, the inventory key opens a fast row of carried items over the darkened paused game;
    the original inventory stays for Classic controls, with the wheel off and in Retail.
  - Changed: choosing an item Indy already holds in hand (a weapon, the lighter, the mirror or an Infernal
    Machine part) now puts it away again in both the original inventory and the new row, in Enhanced builds;
    QOL-off builds select it again. The new row's hint says "Put away" ("Wegstecken") for that item.
  - Added: with Modern keyboard controls the healing items are now on the weapon wheel too. Hold the Health key
    (H by default) to open them, a tap still heals; the mouse wheel switches between weapons and healing items, a
    right click sets the item for quick healing (#63).
  - Added: the menus work with the mouse (#69). Moving the pointer over a row highlights it, clicking chooses it,
    and the plus and minus signs on quantities and the arrows on choices can be clicked and held. With the
    Modern keyboard style W, A, S and D also move through the menus like the arrow keys, while the save
    name and scheme name fields still type those letters. The setup window follows the mouse too.
  - Fixed: quantities in the store were shown as "0.00"; they now show whole numbers.
  - Added: on Windows, Jones3D.exe now shows its name, version and licence under Properties > Details.
  - Changed: on Windows an MSI installer replaces the setup program. It updates an existing install in place
    and keeps saves and settings. Installs made for all users have to be uninstalled first. The old setup was
    wrongly flagged by some virus scanners.
  - Known issue: the ship level (Pudovkin) and the Aetherium level can crash on Linux systems without a working
    graphics driver, where the software driver (lavapipe) is used. Real graphics cards are not expected to be
    affected.

## Jones3D EX 0.10.4
  - Fixed: Indy could no longer use switches, buttons and doors for a while after loading a save,
    restarting or entering a new level (#70).
  - Known issue: the ship level (Pudovkin) and the Aetherium level can crash on Linux systems without a working
    graphics driver, where the software driver (lavapipe) is used. Real graphics cards are not expected to be
    affected.

## Jones3D EX 0.10.3
  - Fixed: levels with many textures no longer overload the graphics driver while they load, which could crash the game
    on Linux with NVIDIA graphics cards (#60). The reported crash is not yet confirmed to be fixed.
  - Known issue: the ship level (Pudovkin) and the Aetherium level can crash on Linux systems without a working
    graphics driver, where the software driver (lavapipe) is used. Real graphics cards are not expected to be
    affected.

## Jones3D EX 0.10.2
  - Fixed: a possible crash on Vulkan is now handled: the graphics card can't provide a buffer for shader values. No
    reported crash is confirmed to come from it.
  - Known issue: the ship level (Pudovkin) and the Aetherium level can crash on Linux systems without a working
    graphics driver, where the software driver (lavapipe) is used. Real graphics cards are not expected to be
    affected.

## Jones3D EX 0.10.1
Not published; its changes are part of 0.10.2.

  - Added: every run now writes a log file, `JonesLog.txt` in the user folder, so a crash or a frozen picture can be
    looked into afterwards; the run before it stays as `JonesLog-previous.txt`. It holds the game version, the system,
    the graphics card and driver, the graphics settings, the levels and saves loaded, and warnings and errors. Each file
    stays under 2 MB, and your user name and home folder are left out. Please attach both files when you report a
    crash. `log.mode` 2 now adds more detail to the same file.
  - Fixed: two graphics errors that could crash the game are now handled: a Vulkan driver that runs out of descriptor
    sets, and a Direct3D 12 frame with very many texture changes. No reported crash is confirmed to come from them.
  - Fixed: another possible crash on Direct3D 12 is now handled: the graphics card can't provide a buffer for shader
    values. No reported crash is confirmed to come from it.
  - Fixed: large dark squares piled up behind the raft instead of its wake (#49). The packages now contain the
    wake's two files, and without them the original ripples are drawn.
  - Changed: when the graphics card stops responding, the game now says so in a message, names the log file and closes,
    instead of crashing or freezing in most cases. Progress since the last save is lost. This doesn't prevent the
    graphics card from failing.
  - Known issue: the ship level (Pudovkin) and the Aetherium level can crash on Linux systems without a working
    graphics driver, where the software driver (lavapipe) is used. Real graphics cards are not expected to be
    affected.

## Jones3D EX 0.10.0
  - Changed: with the Modern keyboard style Indy runs by default and Left Shift is a slow walk:
    A and D step sideways and S walks backwards.
  - Fixed: the Default to Run option was forgotten after a restart; it is applied again at startup.
    The Modern keyboard style has its own setting (`gameplay.modernDefaultRun`, on by default), so
    players who update run by default too; Options > Gameplay > Default to Run switches it off for
    the keyboard style in use. Classic keeps the original `gameplay.defaultRun`.
  - Fixed: with the target lock held, A and D step sideways at walking pace too.
  - Changed: holding the quick-step modifier (RB or Left Alt) for more than 0.4 s keeps stepping,
    one whole step after the other, while the direction stays held; a short tap still takes one precise step.
  - Changed: in the Left Shift slow walk a tap of W or S takes one precise quick-step; held past
    0.4 s the walk or backward walk takes over in the same frame.
  - Added: a healing item page on the weapon wheel. While a pad-opened wheel is open, D-pad down shows the five
    healing items and D-pad up returns to the weapons; point and release Y to use an item, or press D-pad down on it to
    set it for quick healing, and again on that item for Automatic. Items Indy does not have and the poison kit while he is
    not poisoned are dimmed and cannot be used. With the wheel closed D-pad down uses the chosen item or the automatic
    order; the choice is saved with the game. Off in Retail.
  - Added: quick whip on E in the Modern keyboard style when no action is bound to E (a player's own binding wins).
    The Classic style, the Retail profile and builds without the QOL options keep E as before, and with the quick whip
    option off E does nothing. Key 1 still quick-whips at a target and otherwise selects the whip.
  - Fixed: F5 saves and F8 loads, as in the original game; they did nothing before in EX. The pause menu has a Quick
    Save row too. A damaged quick save is logged and the game goes on; a key bound to an action stays that action's.
  - Added: camera axis inversion in Options > Controls. Invert Y axis and Invert X axis flip the right stick's camera
    in the Modern gamepad style; Invert mouse Y axis and Invert mouse X axis flip the mouse camera in the Modern
    keyboard and mouse style. Off by default.
  - Fixed: the Button Layout screen for the controller draws the controller in its real shape, and the lines end
    at the buttons they name.
  - Changed: new installs start with the Modern keyboard and mouse style as well as the Modern gamepad style; picking
    the built-in Modern keyboard and gamepad scheme moves the keyboard and mouse style row to Modern too, and
    resetting it sets both style rows to Modern. Existing settings stay.
  - Changed: the Scheme row shows two built-in schemes, "Modern keyboard and gamepad" and "Classic keyboard and
    gamepad" (was "Keyboard and gamepad"); the three presets of the original game show only for players who use one.
  - Added: a D-pad display (Options > Gameplay). With a gamepad in the Modern style, a small cross in the corner
    shows the lighter, the best health item, the two weapon slots and the weapon in hand. The slots show the
    weapons assigned to them, or previous and next weapon with the wheel off; when unused it dims like the
    health indicator instead of vanishing; off in Retail.
  - Added: a weapon wheel (Options > Gameplay). With a gamepad in the Modern style, hold Y and point at one of
    twelve weapons with the left stick, or with the keyboard and mouse in the Modern style hold Q (when no
    action is bound to it) and point with the mouse; release picks, and the game slows down while the wheel is
    open. A short tap of Y or Q draws the weapon or puts it away. Press D-pad left or right while a weapon is
    marked to assign it to that slot; press a slot to draw its weapon or put it away when already in hand, and
    the two slots travel with your saves; both can be switched off and are off in Retail.
  - Added: easier climbing (Options > Gameplay). Indy grabs ledges in the air and pushes or pulls blocks from a
    less exact position and angle than before, and turns to face a block when he climbs it; off in Retail.
  - Known issue: the ship level (Pudovkin) and the Aetherium level can crash on Linux systems without a working
    graphics driver, where the software driver (lavapipe) is used. Real graphics cards are not expected to be
    affected.

## Jones3D EX 0.9.1
  - Fixed: the Babylon intro no longer hangs without Indy after finishing the first level; the Volcano and Aetherium
    intros hung the same way (#43).
  - Fixed: the mouse pointer is hidden and held in the window while playing, so the mouse camera no longer stops at the
    edge of the screen or window; menus and the console release it (#43).
  - Known issue: the ship level (Pudovkin) and the Aetherium level can crash on Linux systems without a working
    graphics driver, where the software driver (lavapipe) is used. Real graphics cards are not expected to be
    affected.

## Jones3D EX 0.9.0
  - Fixed: water ripples now distort the water (rivers such as Tian Shan's, and the view under water); before,
    only a faint highlight moved over it.
  - Added: Enhanced particles (Options > Display). Snow falls as single drifting flakes; sparks, spray, dust, breaking
    glass, leaves and magic fly apart as separate pieces; big explosions throw out a ring of embers. Off in Retail.
  - Added: Flickering firelight (Options > Display). The lighter, torches and open fires flicker, and their shadows
    move with them; the lighter's flame moves too. Off in Retail.
  - Added: Minecar lamps (Options > Display). The head light and the red rear light of a minecar get brighter and
    larger with its speed and flicker near top speed, on enemy cars too. Off in Retail.
  - Added: Starry sky (Options > Display). The night sky at sea shows real stars behind its clouds, and now and then
    a shooting star. Off in Retail.
  - Removed: the performance level setting. The game always runs at the retail default level 4; an old
    `Jones.cfg` value and the level in an old savegame are ignored.

## Jones3D EX 0.8.1
  - Fixed: memory use grew the whole time the game ran with water ripples or lens flare on (both are on by
    default).
  - Fixed: level geometry stopped casting shadows on characters after changing a display option mid-level.
  - Changed: the lens flare fades out when its centre is behind solid geometry, such as rock between two sky openings.
  - Fixed: F10 opened the cheat console and the game looked frozen. The console takes typed text again, and
    Escape closes it.
  - Fixed: in the Modern gamepad style a stick push no longer gets bound to a weapon or action, which drew the
    machine gun on every push. Controls already saved that way are repaired.
  - Fixed: leaving Options restarts the renderer only when a Display setting changed.
  - Fixed: the left trigger boosts the jeep in the Modern gamepad style.
  - Changed: the button hint at the jeep and minecar says Drive, and shows only where Indy can board.

## Jones3D EX 0.8.0-beta
  - Fixed: the community German patch failed to start (long subtitle lines). Its data is now recognized as a
    known release.
  - Fixed: menus show umlauts and other accented letters from the game's text (German data showed '?').
  - Added: the menus are German when the game data is German, except the setup wizard (Options > Gameplay >
    Menu language chooses). The in-game button hints follow it too.
  - Fixed: scripts with accented letters in comments (the Sea level) no longer read outside the script
    reader's tables.

## Jones3D EX 0.7.1-hotfix-3
  - Fixed: the Temple level intro aborted with the fixed simulation tick on.

## Jones3D EX 0.7.1-hotfix-2
  - Fixed: loading a save in the level you are playing could leave Indy where he stood instead of at the
    saved spot.
  - Fixed: choosing Load in the "Game over" dialog loaded the save, then showed "Game over" again, over
    and over.
  - Fixed: "Save and quit" now saves Indy's exact position.

## Jones3D EX 0.7.1-hotfix-1
  - Fixed: deploying the raft and other inventory items from the inventory menu no longer locks Indy
    in the boarding animation (Tian Shan).

## Jones3D EX 0.7.1-beta
  - Windows releases now ship a setup, `Jones3D_EX-<version>-windows-x64-setup.exe`, next to the zip. It
    installs for the current user by default without an administrator prompt, adds a Start-menu entry and
    an uninstall entry, and can create a desktop shortcut.
  - The Windows packages bundle `innoextract`, so GOG installer files work in the setup wizard on Windows
    as on Linux.
  - `Jones3D.exe` now has the Jones3D EX icon.
  - Fixed: installing from a GOG installer file in the setup wizard unpacked nothing on Windows; the game
    files are now copied as on Linux.
  - Fixed: curly quotes, dashes and the ellipsis in menu texts, such as the GOG licence in the setup wizard,
    showed as question marks.
  - The setup wizard shows Windows folder paths with backslashes.

## Jones3D EX 0.7.0-beta
  - Menus are silent: they no longer play the inventory sounds when you move the selection, accept
    or go back.
  - Drawing a weapon after a quick whip brings out that weapon again, not the whip.
  - Options help texts are shorter and plainer; effect levels read Off, Subtle, Normal, Strong.
  - The Steam Controller works as a gamepad, also with Steam running: keyboard and mouse input that Steam
    generates from the controller is ignored while you play with it; touching the mouse while playing with
    a pad no longer flips the button prompts back and forth.
  - Engine warnings and device information now appear in the game log.
  - Climbing down onto a ledge or climbable wall works with the Modern movement again: push toward the
    drop behind Indy from standing, use the back quick-step, or hold the stick toward the drop for a
    quarter second at the edge. Running at a hangable ledge, Indy now climbs down at the last moment
    before he would run off, unless the jump is pressed before then; the running jump is unchanged.
  - Fixed: cutscene fades (such as the Canyon opening's fade-in under the title) left a dark rectangle
    with uncovered edges on widescreen screens; they now cover the whole screen.
### M11: Shadows
  - **Smooth surface light** (on in Enhanced, off in Retail): the baked light inside large world polygons is now
    blended smoothly from the polygon's corners instead of per triangle, so the faint light/dark diagonal lines
    along the old triangle seams are gone when the camera sweeps. Needs lit faces. Presentation only: traces are
    unchanged.
  - **Contact shadows** (`engine.renderer.contactShadows`, on by default in Enhanced, off in Retail): surfaces whose
    short path toward a fixed overhead light (35 degrees from vertical) is blocked by nearby geometry are darkened,
    so characters and props are grounded; Indy's hat shades his face and his legs cast a soft shadow beside his
    feet. Water, sky and the first-person view are left alone, and the HUD and menus are never shaded.
    **Options > Display** has a **Contact shadows** row. It skips surfaces at a grazing angle to the light,
    ignores blockers that lie on the receiver's own surface, and fades shadows in over the outer 15 percent
    at the screen border, so shadows no longer pop in as the camera turns. The mask is blended over the last
    frames with camera reprojection (0.04 s half life), so a shadow that appears or vanishes fades in over
    about a tenth of a second instead of switching in one frame. Presentation only: traces are unchanged.
  - **Character shadows** (`engine.renderer.shadows`, on by default in Enhanced, off in Retail): the things that
    carry the original blob shadow now cast a real shadow from the same fixed overhead light into a 2048
    shadow map, and the blob is not drawn while the option is on. Off, or when the map cannot be made, the blob
    stays and the image is unchanged. **Options > Display** has a **Shadows** row. Presentation only: traces are
    unchanged.
  - **Light shadows** (Options > Display): the lighter and other dynamic lights near Indy cast shadows from
    characters and level geometry onto the per-pixel lit scene (up to four lights). Wall torches whose glow is
    baked into the level have no dynamic light and cast none. Needs Lighting set to Per-pixel. Presentation
    only: traces are unchanged.
  - **Torch shadows** (Options > Display): torches, flame bowls, lanterns and lamps cast Indy's and other
    characters' shadows by darkening their baked glow. Needs Lighting set to Per-pixel. Presentation only:
    traces are unchanged.
  - Fixed: **ambient occlusion** darkened all floor nearer than a set distance at high resolutions (visible at
    2560x1440), leaving a straight light/dark line across the floor that moved with Indy. The surface direction
    rebuilt from depth was thrown away as degenerate when neighbouring pixels were very close together; that test
    now no longer depends on resolution or distance.
  - Cutscene camera cuts no longer show one tick of a blended in-between view at frame rates above 50
    (the volcano opening flashed a wide shot).
  - The volcano opening no longer flashes a wide shot a quarter second in (a level script reset the zoom
    while the cutscene's own zoom was running). Enhanced only; the Retail profile keeps the original.
  - Loading another level with the fixed tick on no longer crashes in the first frame (the camera kept a room of
    the previous level).
  - Loading a save from another level no longer crashes in the first frame either.
  - Vignette and film grain are now drawn by the Babylon Engine's new post-processing module; they look the same
    as before.
  - **Flight recorder** (`engine.debug.flightRecorder`, on by default): Shift+F12 writes the last ~2 seconds at
    150 fps (300 frames) beside the screenshot as `<screenshot>-last2s/`, for a glitch a screen recording
    drops. It costs a present-sized extra present pass and one copy pass per frame, about 156 MB of video
    memory for the 480-wide ring at 16:9, and one presented-size scratch target.

## Jones3D EX 0.6.0-alpha
### M10: Lighting
  - **Options > Display** has a **Lighting** row (`engine.renderer.perPixelLighting`: Classic or Per-pixel;
    Per-pixel by default in Enhanced, Classic forced in the Retail profile). Per-pixel evaluates the camera's dynamic lights per pixel
    with N·L and the original radius ramp in the lit shader, and the CPU leaves those lights out of the lit vertex
    colour so nothing counts twice: world GOURAUD keeps its baked static light, model GOURAUD and DIFFUSE keep the
    per-draw sector light. It needs lit faces; with them off it behaves as Classic. Classic, sprites, particles,
    polylines, the sky and the HUD are unchanged, and headless traces are identical either way (ADR-0040).
  - Per-pixel lights now fade smoothly to zero at their edge, so the lighter no longer draws a hard-edged disc
    on walls.
### M9: Presentation
#### Gameplay
  - **Quick whip** on the Modern gamepad's LB now works wherever the whip can be used and is instant: the
    whip is in hand on the press, so there is no draw or mount wait before the crack, and the previous
    weapon or empty hands are back as soon as the attack ends, with no holster or draw animation. At a whip
    target it still swings or climbs and switches back, and the keyboard whip-select key still quick-whips
    only at a target before selecting the whip. Normal weapon selection and changes keep their animations,
    and the prompt is unchanged (ADR-0038).
  - **Fixed:** after loading a saved game, putting the whip or a gun away left Indy without the holstered
    model (the whip vanished from his hip after a quick whip). The savegame lost the holster models because
    their static-data index was read back sign-extended.
#### Image quality
  - **Options > Display** has a **Render scale** row (`engine.renderer.renderScale`): the 3D scene renders at
    50, 67, 75, 100 (default), 125, 150 or 200% of the game's resolution, so values above 100% supersample
    the world and values below it trade detail for speed. The final pass resolves the scene to the presented
    size with linear filtering. The video mode, screen coordinates, the 2D/movie layer and save thumbnails
    stay display-sized, and menus stay at the window's native resolution. Applies when the display reopens.
  - **Options > Display** has an **Anti-aliasing** row (`engine.renderer.antiAliasing`, SMAA by default in
    Enhanced and off in Retail). SMAA 1x runs on the tone-mapped 3D scene at the presented resolution,
    smoothing its edges; the HUD, 2D layer, menus and prompts are never anti-aliased. Off presents exactly the
    previous image. Applies when the display reopens.
  - **Options > Display** has a **Sharpening** row (`engine.renderer.sharpening`: Off, Low, Medium or High =
    0, 0.3, 0.5, 0.8; Low by default in Enhanced and off in Retail). One AMD FidelityFX CAS sharpen-only pass
    runs on the presented-size 3D image, after SMAA or the tone map, restoring detail lost to a render scale
    below 100% and the softening of anti-aliasing; the HUD, 2D layer, menus and prompts are never sharpened.
    Off skips the pass and presents exactly the previous image. Applies when the display reopens.
  - **Options > Display** has an **Anisotropic filtering** row (`graphics.anisotropicFilter`, now a level:
    1, 2, 4, 8 or 16; 8 by default in Enhanced and 1 in Retail). It keeps world and model textures sharp
    when they are seen at a slant; an existing `true`/`false` value is read as `8`/`1`. It applies when the
    display reopens and never touches the HUD, 2D layer or menus.
  - **Options > Display** has a **Crisp pixels** row (`engine.renderer.texturePixelated`, off by default).
    It uses nearest minification and magnification for world and model textures, for the original sharp,
    blocky look, while the mip filter stays as configured.
  - A world or model texture whose material brings only its top level now gets a mip chain generated on
    upload when `graphics.mipmapFilter` is not `0`. The levels are box-filtered in colour-aware form, so
    colour-keyed and alpha textures do not bleed their transparent colour, and the world stops shimmering
    when it is minified.
  - The gameplay HUD (health and endurance, item and weapon icons, compass, ammo and the inventory menu)
    draws at the display resolution after the scene's post effects, so it stays sharp at any render scale and
    is never blurred or tinted by them. The scene still renders at the chosen scale.
  - **Options > Display** has a **Field of view** row (`engine.renderer.fov`), 60 to 110 horizontal degrees
    at 4:3 and 90 by default. It applies to the normal first-person and third-person cameras; cutscene
    cameras and a FOV set by a COG keep their authored value. The picture widens but the simulation does
    not: visibility marks, `SIGHTED` messages, AI wake and visibility queries still use the default FOV.
    The `fov` console command still sets the current camera directly.
  - The HUD health and endurance indicators stay at the screen edges inside a centered 16:9 safe area on
    screens wider than 16:9, so they no longer sit in the far corners at 21:9; the 4:3 and 16:9 layouts are
    unchanged. The 3D view and cutscene cameras widen hor+ at any aspect.
  - The intro movie keeps its 4:3 aspect on a wider screen: it is pillarboxed with black bars instead of
    being stretched to the window, and it still fills a 4:3 window.

#### Colour and tone
  - **Options > Display** has a **Tone mapping** row (`engine.renderer.toneMapping`: Clamp, Neutral or
    Filmic; Neutral by default in Enhanced and Clamp in Retail) and an **Exposure** row
    (`engine.renderer.exposure`: 0.5 to 2.0, default 1.0). Neutral is Khronos PBR Neutral, which rolls off
    highlights and leaves midtones nearly unchanged; Filmic is the ACES fitted curve. Exposure scales the
    color before the curve. Clamp at exposure 1.0 presents exactly the previous image. Applies when the
    display reopens.
  - **Options > Display** has a **Brightness...** entry and `engine.renderer.brightness` (0.6 to 1.8,
    default 1.0). The calibration screen shows three symbols on black at scene values 0.03, 0.06 and 0.12,
    drawn with the final tone-map pass's formula, and a 0.05-step slider with **Default** (1.0). It opens on
    the first windowed start when the key is missing from `Jones.cfg`, after the setup wizard and before the
    main menu. OK and Back keep the value and write the key, like the other Options changes, and the slider
    previews the open frame owner at once. The final pass applies the gamma after the operator as
    `pow(saturate(x), 1 / brightness)`; 1.0 skips it and presents exactly the previous image. Applies on the
    next display restart when the key is edited outside the screen.
  - **Options > Display** has a **Colour grading** row (`engine.renderer.colorGrading`: Neutral, Warm, Cool,
    Adventure, Vivid or Muted = 0..5; Neutral in every build). A subtle colour preset is applied in the final
    tone-map pass after the operator and before brightness, from a 32^3 lookup table generated in code and
    stored as a 1024 x 32 `Rgba8` strip. Neutral skips the lookup and presents exactly the previous image;
    the HUD, 2D layer, menus and prompts are never graded. Applies when the display reopens.
  - The intermediate targets of the post-processing chain now use the scene's `Rgba16F` format where the
    device supports it, so a pass before the tone map keeps values above 1.0 instead of clamping them early.
    With no post passes nothing changes.

#### Atmosphere
  - **Options > Display** has a **Bloom** row (`engine.renderer.bloom`: Off, Low, Medium or High = 0, 1, 2, 3,
    with strengths 0, 0.15, 0.3, 0.5; Low by default in Enhanced and off in Retail). A built-in stage before
    the tone map keeps bright parts of the 3D scene (with a soft-knee threshold so display-referred values
    below 1.0 glow too) and blurs them through a half-size prefilter and a downsample/upsample chain. The HUD,
    2D layer, menus and prompts are never bloomed. Off skips the stage and presents exactly the previous
    image. Applies when the display reopens.
  - **Options > Display** has a **Water ripples** row (`engine.renderer.water.ripples`; on by default in
    Enhanced and off in Retail). A stage after the post-processing chain and before depth of field animates
    only the pixels the normal target tags as water: two scrolling sine layers offset the scene sample and a
    faint view-dependent highlight is added, phased by the frame's game time so the water pauses with the
    game. The offset is a constant fraction of the output height, so its pixel size follows the resolution,
    and a sample that leaves the water falls back to the unoffset sample so edges do not smear geometry. The
    HUD, 2D layer, menus and prompts are never touched; Off skips the stage and presents exactly the previous
    image. Applies when the display reopens. Screen-space reflections are not built: translucent water does
    not write depth, so the depth target holds the scene behind it rather than the water plane.
  - **Options > Display** has an **Ambient occlusion** row (`engine.renderer.ssao`: Off, Low, Medium or High =
    0, 1, 2, 3; Low by default in Enhanced and off in Retail). A stage after the water ripples and before
    depth of field reconstructs view-space positions and normals from the depth target, gathers 8, 12 or 16
    hemisphere samples at half resolution in a fixed 4 x 4 rotation pattern, blurs them depth-aware and
    multiplies the HDR scene by the occlusion term. Wall corners, creases and contact areas darken; the sky,
    translucent water, HUD, 2D layer, menus and prompts are left unchanged. The radius follows the game's
    world scale (Indy is about 0.2 units tall) and the range falloff reaches zero by twice the radius, so a
    nearby character no longer darkens the scene behind him. Off skips every pass and presents exactly the
    previous image. Applies when the display reopens.
  - **Options > Display** has a **Light shafts** row (`engine.renderer.lightShafts`: Off, Low, Medium or High
    = 0, 1, 2, 3, with strengths 0, 0.25, 0.5, 0.8; Low by default in Enhanced and off in Retail). A
    screen-space stage after depth of field and before bloom masks the bright sky, finds its
    luminance-weighted position on the GPU, and adds a radial blur of the mask to the HDR scene, scaled down
    on the sky itself so the clouds stay crisp. Sky and water faces are tagged in the normal target's alpha
    for this stage and the later water work; the colour image is unchanged. The fade follows about 0.3 s of
    game time, the HUD, 2D layer, menus and prompts are never touched, and Off skips every pass so the image
    is exactly the previous one. Applies when the display reopens.
  - **Options > Display** has a **Lens flare** row (`engine.renderer.lensFlare`; on by default in Enhanced and
    off in Retail). A stage after light shafts and before bloom reuses the shaft stage's GPU-reduced sky
    centroid and smoothed strength (without the shaft blur when shafts are off) and adds tinted ghosts along
    the light-to-centre line plus a soft halo, scaled by the visible-sky strength. No sky visible or an
    off-screen light adds nothing, the HUD and menus are untouched, and Off skips the pass so the image is
    exactly the previous one. Applies when the display reopens.

#### Camera effects
  - **Options > Display** has **Depth of field (cutscenes)** and **Depth of field (gameplay)** rows
    (`engine.renderer.dof.cutscenes` and `.gameplay`; both on by default in Enhanced and off in Retail, with
    `engine.renderer.dof.strength` 0.5 to 2.0 at 1.0). A stage after the post chain and before bloom softens
    the 3D scene away from the camera's focus, read each frame without touching the simulation. Cutscenes
    soften both nearer and farther than the focus; gameplay softens only the far background, starting at six
    times the focus distance and at least 1.5 world units away so the foreground and nearby geometry stay
    sharp. The HUD, 2D layer, menus and prompts are never softened. Both off skip the stage and present
    exactly the previous image. Applies when the display reopens. The effect was retuned to be subtler: the
    gather radius and both ramps were reduced, so the current defaults are gentler than the first pass.
  - **Options > Display** has a **Motion blur** row (`engine.renderer.motionBlur`: Off, Low, Medium or High =
    0, 1, 2, 3; Low by default in Enhanced and off in Retail). A stage after ambient occlusion and before
    depth of field reprojects each pixel through the previous frame's camera, using the same depth
    reconstruction as the ambient-occlusion pass, and gathers the scene along the screen-space velocity; the
    sky blurs with camera rotation, and nothing drawn or the first-person overlay (scene depth below 0.1)
    stays still. A camera cut, a paused frame (zero game-time step), a teleport or a large snap resets the
    history and skips the stage, and so does the first frame after open. The blur length is clamped as a
    fraction of the output height. The HUD, 2D layer, menus and prompts are never blurred. Off skips the
    stage and presents exactly the previous image. Applies when the display reopens.
  - **Options > Display** has **Vignette** and **Film grain** rows (`engine.renderer.vignette` and
    `engine.renderer.filmGrain`; both off in every build). They run on the presented-size 3D image after SMAA
    and sharpening and before the HUD composite. The vignette darkens the corners with an aspect-corrected
    radial falloff and leaves the centre unchanged. The grain is deterministic luminance noise from a hash of
    the pixel and a game-time frame counter, weaker in the highlights and with zero mean. Neither touches the
    HUD, 2D layer, menus or prompts; with both off the pass is skipped and the image is exactly the previous
    one. Applies when the display reopens.

#### Frame rate
  - **Options > Display** has a **Frame rate limit** row (`engine.renderer.frameLimit`: V-Sync, 30, 60, 120,
    144, 240 or Unlimited = 0, 30, 60, 120, 144, 240 or -1; V-Sync by default). V-Sync keeps the display's
    own pacing; a numeric cap presents immediately with V-Sync off and waits after each present for a
    drift-free wall-clock deadline, so presentation is capped without changing game time or the simulation;
    Unlimited turns V-Sync off with no cap. The wait is off in headless runs and while a level loads, which
    keeps its fast path. The row applies at once. The Babylon render device now exposes V-Sync, immediate and
    mailbox present modes to its backends.
  - **Options > Gameplay** has a **Simulation tick** toggle (`engine.sim.fixedTick`: Off, or On at 50 Hz;
    on by default in Enhanced and disabled in Retail) that selects the fixed simulation tick. 50 Hz matches
    the game's original 20 ms physics step, so every tick runs a physics step; at 60 Hz every sixth tick had
    none and airborne motion stuttered. On, the Enhanced simulation runs `sithUpdate` at the fixed step and
    draws extra frames by interpolating thing positions and orientations, the camera, puppet animation and
    the sound listener. Visibility marks, AI waypoint lasers and polyline updates move onto the tick, so
    draw-only frames change nothing. Old values (`30`, `60`, `120`) map to On at 50 Hz, and a negative value
    keeps the build's default. The value is read at startup, so it applies when the game restarts, and the
    help text says so. QOL-off/Retail builds ignore the key. The headless `--fixed-tick` and `--draw-step`
    options drive it for tests; a headless run without `--fixed-tick` stays off, so the trace references and
    existing scripts keep the measured-frame loop.
  - **Smooth jumps and falls** on the fixed tick. Camera look, focus and camera-spot values now interpolate
    with the camera pose, and a track replaced, removed, appeared or looped between ticks crossfades the
    complete previous and current tick skeletons in world space, so every drawn joint stays between the two
    tick poses and no old keyframe supplies a wrong frame. A track change that cannot be blended safely snaps.
    Physics still integrates in 20 ms substeps, so a 50 Hz simulation tick matches it and removes the airborne
    one-frame stall that 60 Hz produces.

## Jones3D EX 0.5.0-alpha
### M8: Release
  - This is version 0.5.0-alpha (tag `v0.5.0-alpha`), the first Jones3D EX release; `Jones3D-headless --version` and
    `Jones3D --version` print it.
  - The setup wizard and every in-game menu (main menu, Options and its tabs, pause, save/load, store,
    statistics, level completed, game over and message boxes) now draw at the window's native resolution, so
    menu text stays sharp on large displays and at any game render resolution. The layout, skins, fonts,
    prompts and sounds are unchanged.
  - Release packages: a Linux AppImage and a Windows zip, both without game data. The AppImage runs from
    one file and installs nothing; the zip is extracted into a folder and needs no Visual C++
    redistributable. Players point either at their own copy of the game.
  - On a first start without game data the windowed game opens the **Jones3D EX Setup** wizard before its
    own window. It finds installed Steam and GOG copies, GOG offline installer files in the download
    folders, the two CDs and any folder you choose, shows the source's licence, and copies the files into
    `GameData` with progress, cancel and a disc 2 step. The source is only read.
  - The wizard installs into `<user dir>/GameData` by default, or `<executable folder>/GameData` for **Next
    to the game**, which needs a writable program folder. A complete `GameData` beside the executable also
    makes that folder the user directory. The old saved games can be copied during setup.
  - **Options > Game data** shows the release and folder in use and runs the setup again without deleting
    folders by hand. A rerun copies into `GameData.new` and keeps the old data on Cancel or an error; the
    entry is disabled while a level is loaded, so it is a main-menu action.
  - Leaving Options with Back, Esc or the gamepad's B now keeps the changes, like the **Apply** row. The
    separate Cancel row is gone, and the nested control-scheme editor's Back also keeps its edits.
  - The Controls tab shows a **Mouse camera** row. It is on by default for a new Enhanced install; the
    Retail profile keeps the original off default.
  - A fresh install now uses the default control scheme for the keyboard and gamepad. Before, it fell
    back to the original built-in bindings (gamepad A jumped) until the Controls tab saved a scheme.
  - A small hint appears at the bottom centre of the screen when Indy can interact: **Use**, **Pick up**,
    **Push**, **Pull**, **Push | Pull**, **Climb up** or **Climb**, plus **Swing** and the whip's **Climb**
    while the whip is drawn. It appears only when a COG linked to the target handles the activation message,
    so a decorative COG-linked thing does not offer a dead prompt. Each hint uses the Xelu icon of the key or
    pad button its press really reads (Activate, Jump or Forward), for the last used device, and follows
    rebinding. Options > Gameplay has an **Interaction prompts** row (`ui.hud.interactionPrompts`), on by
    default in Enhanced and locked off in Retail. It draws at the window's native resolution and never changes
    the simulation. The developer log records each prompt change with the target and the handler COG names.
  - **Quick whip** draws the whip, uses it, and switches back to the previous weapon or empty hands. LB
    cracks the whip anywhere it can be used normally and swings or climbs at a whip target; the whip select
    key, 1 by default, keeps its target-only quick whip and otherwise selects the whip. LB is the Modern
    gamepad style's step-left row (now named **Quick whip** in Button Layout), and the prompt shows **Swing**
    or **Climb** with that device's binding. Options > Gameplay has a **Quick whip** row
    (`gameplay.quickWhip`), on by default in Enhanced and locked off in Retail (ADR-0038).
  - Options > Controls opens separate **Controller** and **Keyboard & Mouse** Button Layout screens: one
    framed row per action with its input icon, a scrolling list and a pad diagram with action callouts.
    Bind replaces that device's binding, the visible **Reset to defaults** row restores its defaults after a
    question, and Back keeps and applies the changes. The reset prompt shows the pad's Y/North button or the
    keyboard's R, and both remain shortcuts. This replaces the old one-list rebind editor (ADR-0036).
  - **Reset to defaults** now works for every control scheme, including the built-in ones. On a built-in
    scheme it restores the shipped bindings and, on Apply, removes the player's older saved copy of that
    scheme instead of writing a new one, so later default changes (such as a new quick whip binding) reach
    an existing install. Custom schemes reset to the current style's defaults as before (ADR-0036).
  - A new install starts fullscreen at the display's current desktop resolution instead of 640x480. Headless
    runs keep 640x480, and an existing `Jones.cfg` size always wins.
  - In an AppImage, **Next to the game** installs beside the `.AppImage` file instead of into the temporary
    read-only mount, and the startup data search looks there too.
  - The windowed game writes settings and saves to a per-user directory (`~/.local/share/Jones3DEX/` on
    Linux, `%APPDATA%\Jones3DEX\` on Windows), so it runs from a read-only or shared install. An existing
    `Jones.cfg` and existing savegames are copied there when they are missing, and the old files are kept.
    Pass `--user-dir <dir>` to choose another folder; headless runs stay in the working directory unless
    given `--user-dir`.
  - With the setup wizard's **Next to the game**, settings and saves stay next to the game too; the per-user
    folder is created only when it is the folder the game uses.
  - The startup data search is now `--data <dir>`, `installPath` in `Jones.cfg`, `<user dir>/GameData`,
    next to the executable, `<executable folder>/GameData`, then the working directory. Finding and
    installing the data is the setup wizard's job. `--data`, `--hash-data <dir>` and `--user-dir <dir>` remain
    developer options; `--hash-data` prints the hash rows for a release and runs without a display.
  - At startup the game checks the game files against a table of known releases by size and SHA-256. A known
    release is logged by name and an unknown one gets a warning naming the files; the game still starts. The
    setup wizard writes the cache in the user directory, so the first start after installing is quick.
  - Clicking **New Game** with the mouse no longer skips the intro movie; a click during the intro still
    skips it.

### Hard fork of OpenJones3D
  - The project continues as **Jones3D EX**, an enhanced source port on the new Babylon Engine. See the
    [roadmap](Docs/Roadmap.md) and the [architecture docs](Docs/arc42/README.md).
  - The last state compatible with OpenJones3D is tagged `upstream-compatible-final`. Entries below are
    OpenJones3D's own history.
  - The game builds natively on Linux and other systems, 32-bit and 64-bit, and on 64-bit Windows, and runs
    headless there.
  - Binary compatibility with the retail executable is gone: Windows builds always produce the standalone
    `Jones3D.exe`. The `Jones3D.dll` injected into `Indy3D.exe`, its launcher, the `JONES3D_STANDALONE` option
    and the post-build copy options (`JONES3D_ENABLE_POST_BUILD_COPY`, `JONES3D_POST_BUILD_COPY_DIR`) are removed.
  - `Jones3D-headless` and the windowed `Jones3D` accept `--load <save.nds>`; headless state files start with the
    run's simulation settings (`cvar game.profile enhanced`).
  - Native builds use the same random number generator as the original (Microsoft's `rand`), so AI, COG
    `rand` and other random choices follow the retail sequence; this also makes the jeep's bumps work natively.
  - Fixed native crashes: starting with the intro movie, and starting in a directory without game files.
  - Loading a save or level no longer risks a crash from a stale lip-sync pointer on 64-bit.
  - Malformed sound files are refused instead of read out of bounds.
  - Two profiles are planned for players: Enhanced (the default, every enhancement on) and Retail.
  - The main view's depth range is 0.1..1.0 (it went negative just in front of the camera), so geometry very
    close to the camera is no longer cut away by the depth clip.
  - High-poly models (`engine.renderer.hipoly`) are off by default again: the high-poly Indy model opens gaps at
    the elbows during the backward step. Options > Display > Hi-poly models turns them back on; configs that
    already set the key keep their value.

### Upstream fixes (OpenJones3D develop)
  - Renderer fixes from OpenJones3D: orthographic clipping of textured and lit faces, light attenuation on
    faces, safer render batches (16-bit index limits, faces with an invalid depth sort last), and fading
    inventory icons no longer hide overlapping icons.
  - Inventory and HUD fixes from OpenJones3D: the inventory theme stops before gameplay sound resumes instead of
    restarting after the menu closes, held menu keys keep repeating, backpacks keep their item amounts, level
    times above 255 hours are kept, and a failed quick load no longer leaves saving disabled.
  - Simulation fixes from OpenJones3D: COG functions push their documented results on every path and
    `SetThingStateChange` takes its arguments in the retail order (thing, type, param); AI listening, turning,
    firing and mine-car steering, savegame and multiplayer state messages, effects, the overlay map, actors,
    items, weapons and explosions match the original or have its bugs fixed.

### M7: Playable
  - Sound plays in the windowed Babylon build through miniaudio, including cutscene sound, and the Sound
    settings screen chooses the output device (stored in `engine.audio.outputDevice`). Headless runs use the
    Null audio device and stay silent.
  - The Babylon builds save and load. The Save, Load and Exit screens list the save folder with thumbnails,
    start a new save with the level's display name and the date and time, and write the portable thumbnail
    every column captures. Save rows show the level's display name, and a save without a thumbnail shows no
    empty image. The main menu's background is the finished load-screen map with its title.
  - Menus opened from another menu keep the session's background instead of stacking the previous screen behind
    them, and the background is dimmed once. Each modal frame clears depth before redrawing, so a closed panel
    cannot remain visible.
  - Gamepads, mouse motion and the mouse wheel work in the Babylon column, and text input fills save names and
    the other text fields. The windowed build loads the player's control scheme from `controls.configFile` and
    binds it; headless runs keep the engine's default bindings.
  - A connected gamepad is always on and works together with the keyboard and mouse. New installs get a
    default keyboard-and-gamepad scheme, the Controls screen has no controller toggle, and the old
    `controls.controller` key is ignored and removed on the next save.
  - Gamepads rumble on damage, on the local player's weapon fire and near explosions. Rumble is on by
    default in both profiles, is presentation only, and the Controls screen has a Rumble row
    (`engine.input.rumble`) to turn it off.
  - Control styles are per device: `engine.input.keyboardControlStyle` (Classic by default) and
    `engine.input.gamepadControlStyle` (Modern by default) on the Controls tab. The camera-relative
    movement translator and its quick-step, quick-select and target lock run in both styles; Modern
    adds the mouse or right-stick free camera and, on the keyboard, A/D lateral movement. Quick-step
    is a held modifier (RB or Left Alt) plus a direction, target lock is LT, `F` and the right mouse
    button with sidesteps and a timed back step. New installs get a "Modern keyboard and gamepad"
    default scheme (WASD and arrows, mouse look, Space jump, Ctrl and the left mouse button to
    activate and fire, R draw, V or the middle mouse button to snap the camera); Classic keeps the
    camera following Indy and the classic mouse bindings. A remembered scheme is never replaced.
    The keyboard and mouse default to Classic, which is the keyboard behaviour before this option;
    choosing Modern adds A/D movement and lets the mouse orbit the free camera. The true original
    tank movement remains only in the Retail profile. The old `engine.input.controlStyle` is read
    once for migration, and an existing config with only that key is not rewritten until the style
    is changed in Options. Starting, stopping and reversing move at
     once without the original transition animations. Quick-step left and right keep the original sidestep force moves; forward
     and back step visibly over the sidestep distance and time instead of hopping or teleporting. Locked
     sidesteps play twice as fast at the same distance, a held backward stick backpedals continuously at
     that locked speed, and the lock only needs the camera, not Indy, to see the target. Underwater, the left stick steers
     Indy through the camera's yaw and pitch and swims forward along that direction; on the surface
     the original camera-relative swim and ledge grab stay unchanged.
  - In the Modern style the inventory works with a gamepad: the D-pad or left stick moves, A selects and B
    closes it, and Indy no longer turns while it is open. It opens with the current weapon's column selected,
    and choosing the weapon Indy already holds puts it away. The button that leaves a menu or the inventory
    no longer acts in the game (choosing Resume with A no longer jumps), and closing a menu is silent.
  - Fixed a crash when opening the inventory with a scheme that binds Activate to the right trigger.
  - One tabbed Options screen replaces the separate Gameplay, Controls, Display and Sound screens and the old
    Settings hub. Tabs switch with Q/E, LB/RB or a click on the strip, settings draw as `◀ value ▶` rows with a
    help column for the focused row, and the Display tab drops the Performance row while the stored
    `graphics.performanceLevel` and the level in savegames keep working.
  - In-game menus replace the Win32 dialogs. A main menu at startup (Continue, New Game, Load Game, Options, Exit Game) replaces
    the launcher: `startMode` 5 opens it, the windowed build also opens it for a missing value or 2, and values
    1, 3 and 4 run their screens after display and sound start, while `--load` still loads directly. The pause
    menu on Escape or gamepad Start offers Resume, Save, Load, Options, Statistics and Exit; the HUD menu
    opens on the active control scheme's interface key, with Tab and gamepad Back as a fallback while a scheme
    binds none. The HUD menu's system items (Statistics, Save, Load, Settings and Exit) are off by default
    because the pause menu on Escape or gamepad Start replaces them; `engine.ui.hud.systemIcons` true brings
    them back.
  - The Gameplay, Display and Sound settings screens keep their original options and effects, and Statistics,
    Level Completed, Store and Game Over are in-game screens too. New labels are English for now.
  - The main menu's Quit button and the in-game Exit now end the game, as closing the window does.
    Quitting from the main menu exits with status 0 instead of reporting a startup failure.
  - The quicksave text now hides after one second of game time in the windowed build.
  - Fullscreen works from the Display screen and with Alt+Enter, which also writes `graphics.window`.
  - The Controls screen rebinds keys and gamepad buttons: a scheme picker, one rebind list for keys
    and gamepad controls, and a reset to the defaults.
  - Player physics always runs at the original 50 Hz (20 ms) step. This fixes ledge grabs that broke at the
    old 150 Hz default, and the `engine.physics.fixedTimestep` setting is ignored.

### M6: The Babylon renderer
  - The Babylon column renders the game through SDL3 GPU on Vulkan, Direct3D 12 or Metal, whichever the system
    provides: the 3D scene, the 2D layer, HUD and console text, and the intro movie and cutscenes (silent until
    the audio work in M7). The windowed `Jones3D` runs the game in a window; `Jones3D-headless` runs without a
    window or GPU.
  - Windows builds are now 64-bit only, through the same Babylon column as Linux and macOS. The Win32, DirectX 9
    and DirectX 6 builds are gone, along with the DirectSound drivers and the bundled DirectX SDK; 32-bit
    Windows is not supported.
  - `Jones3D-headless` and `Jones3D-replay` accept `--render null|gpu`; `Jones3D-replay --render gpu
    --frames-out <dir>` renders a capture to BMP frames, and `--normals` also writes each frame's normal target.
  - World surfaces and models reach the renderer with view-space normals (`engine.renderer.litFaces.enabled` in
    `Jones.cfg`, on by default), for the per-pixel passes to come; the picture is unchanged, and off restores
    the classic path exactly.
  - Savegame thumbnails are portable now: every column captures the back buffer, scales it to 128 x 96 and writes
    the same RGB bytes as before, and a save proceeds without a thumbnail when the back buffer cannot be locked.
    The save and load screens still come with the audio and dialogs in M7.

## v0.4.0
### DirectX 9 Port, Redesigned HUD, Auto Aim Reticle, Enhanced Graphics & Gameplay QOL Improvements
### General:
  - Added **DirectX 9** port:
    * Added Direct3D9 port for `stdDisplay` & `std3D` modules (6290b4b)
    * Added DirectInput8 port for `stdControl` module (a465622)
    * Added DirectSound8 port for `sound` module (9fde6dc)
    * Abstracted `stdComm` (a465622)
  - Refactored & Added new rdVector functions: (5239a55, 68dc8b7, f1ed7a9, b23651f, a74d948, bff6f47, 6aab22c)
    * `rdVector_IsZero2`, `rdVector_IsZero3`, `rdVector_IsZero4`
    * `rdVector_ScaleAdd2Acc`, `rdVector_ScaleAdd3Acc`, `rdVector_ScaleAdd4Acc`
    * `rdVector_MultAcc2`, `rdVector_MultAcc3`, `rdVector_MultAcc4` 
    * `rdVector_Zero2`, `rdVector_Zero3`, `rdVector_Zero4 `
    * `rdMath_ProjectPointOntoPlane`, `rdMath_ProjectPointOntoPlaneNormalized`
    * `rdVector_Equal2`, `rdVector_Equal3`, `rdVector_Equal4`,
    * `rdVector_SmoothDamp2`, `rdVector_SmoothDamp3`, `rdVector_SmoothDamp4`
    * `rdVector_SmoothDamp2Acc`, `rdVector_SmoothDamp3Acc`, `rdVector_SmoothDamp4Acc`
    * `rdVector_IsNAN2`, `rdVector_IsNAN3`, `rdVector_IsNAN4`
  - Added dead code found in debug version (b042bea)
  - Added new macro `RDVECTOR_NEG3` (e78e93b)
  - Fixed names of thing move animation functions in `sithAnimate` module (db77fe8)
  - Renamed `sithCollision_CheckDistance` to `sithCollision_CheckFloorDistance` (b0b6116)
  - Fixed debug assert macro in `rdroid` module (4ec9416)
  - Added functions for copying array of `rdVector*` (58ade59)
  - Added `rdQClip_Face3T` from debug version (7f9159a)
  - Implemented missing block allocation functions of `stdMemory` module (b99b92a)
  - Implemented modules:
    * `sithPlayerActions` (67f2eab)
    * `sithVehicleControls` (63685d3)
    * `sithPlayerControls` (d31ee9b)
    * `sithAIMove` (05c806d,2a0eb0f)
    * `sithAIUtil` (2a0eb0f)
    * `sithAIInstinct` (2a0eb0f)
    * `sithMulti` (2a0eb0f)
    * `sithDSS` (2a0eb0f)
    * `sithDSSThing` (2a0eb0f)
    * `smush` (2a0eb0f)
  - Reached 3,200/3,200 implemented functions in the tracked engine reconstruction, including SMUSH/INSANE movie playback. (2a0eb0f)
  - Moved high poly option to advance display settings (7b58bff)
  - Fixed selecting stored MipMap filter mode in developer dialog (ad1633c)
  - Added new graphic options for MSAA, anisotropic texture filtering and mipmap auto gen to display settings (77df36d)
  - Set trilinear texture filtering and triple buffer option as default options in display settings (77df36d)
  - Fixed releasing of front buffer DC object (84a53aa)
  - Renamed `rdCamera` field `orient` to `viewMatrix` (5382bba)
  - Fixed `rdFace_New` function name (ccc602c)
  - Fixed `pLine->face.aTexVertices` allocation size in `rdPolyline_NewEntry` (ccc602c)
  - Fixed logic error in `stdMemory_Close` where incorrect check for module being open was performed (26430c4)  
    This error prevented check for memory leaks when module was open. 
  - Added new module `stdJSON` for parsing and writing JSON files (575cf36)
    This new feature adds new dependency: `Jansson`
  - Added new module `stdConfig` for storing engine configurations (68d6e6b)
  - Refactored boolean functions and add new functions to store / retrieve binary data in `wuRegistry` module (970dab5)
  - Added new function `Sound_GetChannelPlayProgress` for retrieving current play progress of a sound channel (81efaf9)
  - Added implementation for creating MineCar user block (e1beaca)
  - Added new macros for max puppet modes and calculating puppet major mode from armed & move modes (7d3cc1b)
  - Refactored enum `SithThingMoveStatus` (14236fa)
  - Added implementation for updating physics of attached/detached, underwater, climbing, raft thing (3a6fffa)
  - Added partial implementation for updating physics of MineCar thing (3a6fffa)
  - Added implementation of `sithPhysics_FindFloor` function (3a6fffa)
  - Added github actions CI for building DirectX 9/6 (82d5ba3)
  - Renamed collision system function `sithCollision_FindActivatedThing` to `sithCollision_FindItemThing` (0fe8351)
  - Renamed collision functions for checking LOS (09434a9)
  - Fixed bug to correctly update key press state in `stdControl_ReadKey` function (c98937b)
  - Added check for model render type `sithThing_GetThingMeshIndex` function (431c683)
  - Added `sithPhysics_CalcWheelRotationAngle` function (adacbeb)
  - Added data buffer utility functions to `stdUtils` module (e50873b)
  - Fixed code to use correct physics union member and fields (714cfbc, 4a828da)
  - Refactored and cleaned the `sithFX` module (eecb68f, fa7dbf6)
  - Added functions `sithPlayerControls_CalculateThrust`, `sithPlayerControls_CalculateYawVelocity` & `sithPlayerControls_CalculateAcceleratedThrust` (04b311b, e3de290)
  - Added function checking if cos angle is in slope range; `sithPhysics_CheckSlopeAngle` (d650f3e)
  - Added `J3D_QOL_VALUE` macro (0a0bba7)
  - Added type alias `tStdColor` (9e8b848)
  - Added additional RHW scale macro `RD_FIXEDPOINT_RHW_SCALE_X6` (857ae72)
  - Added interpolation function `stdMath_SmoothDamp` & `stdMath_Expm1f` (e5ea49b)
  - Added PI constant macros `STDMATH_PI` & `STDMATH_PI_F` (d8b0006)
  - Fixed inline declaration for `rdVector` functions (a74d948)
  - Changed definition of 3D vector constants to be defined in the code (a74d948)
  - Added `rdModel3` functions for bending joints with smooth damp interpolation (7f762e3)
  - Added `sithActor` head rotating function with optional delta smooth damp interpolation (6c43467)
  - Added vehicle check function for thing object and physics info (7add165)
  - Refactored `SithActor` & `SithThing` structs and move ai state change fields to `SithActor` (2f71a7e)
  - Renamed `sithPuppet_StopForceMove` to `sithPuppet_FinishForceMove` (88f971a)
  - Added new `sithPuppet` module functions `sithPuppet_SetMoveModeEx` & `sithPuppet_GetArmedMode` (4e964f7)
  - Renamed `SithThing` field `transformedPos` -> `cameraSpacePos` (1786796)
  - Refactored `SithActorInfo` strict by replacing weapon state fields with new `SithActorWeaponInfo` struct (b3656d7)
  - Renamed `sithWeapon_InitializeActor` -> `sithWeapon_InitializeActorWeapon` (b3656d7)
  - Renamed `sithWeapon_UpdateActorWeaponState` -> `sithWeapon_UpdateActorWeapon` (b3656d7)
  - Added documentation for game engine architecture (96d4c57)
  - Added documentation for COG scripting language (96d4c57)
  - Added documentation for engine configuration (96d4c57)
  - Fixed launcher DLL injector to use absolute paths, preserve Windows command-line quoting, load the DLL with `LoadLibraryW`, and clean up process resources on injection failure. (e18b9f5)
  - Fixed JonesFile resource bounds handling by accepting the final file handle slot and ignoring extra GOB files beyond the fixed resource array. (dd3aeeb)
  - Improved GOB cleanup and validation, including failed-load cleanup, shutdown state handling, directory bounds checks, seek/read clamping, and EOF behavior. (245cb3b)
  - Fixed stdConffile, file/path helper edge cases, including short config lines, empty path concatenation, Win32 find handle cleanup, and file-existence handle leaks. (7532d41)
  - Added optional runtime guard macros for release-build safety checks in std modules. (4ebf236)  
    This adds a `JONES3D_RUNTIME_GUARDS` CMake option and marks non-QOL guarded builds as `legacy-hardened`.
  - Added bounded `stdFnames_ChangeExtEx` helper and updated `stdFnames_ChangeExt` to use it while preserving the original ABI. (4ebf236)
  - Fixed std print/file formatting helpers to reject invalid inputs (4ebf236)  
    This avoid path format-string misuse, and avoid writing negative or oversized formatted byte counts after truncation.
  - Fixed BMP load/save validation in `stdBmp` (4ebf236)  
    This includes row padding, image-size bounds, header-size checks, `bfOffBits` seeking, VBuffer lock handling, and partial-load cleanup.
  - Fixed `stdConffile` error paths and include handling (4ebf236)  
    This includes stack overflow reporting, failed-open stack restore, line-buffer allocation cleanup, and formatted write truncation warnings.
  - Fixed GOB resource loading and file-handle validation in `stdGob` (4ebf236,5c1935e)
    This includes unsupported mmap fallback, directory bounds checks, failed-load cleanup, invalid seek/read rejection, and handle state cleanup.
    Directory and file-handle state checks use `JONES3D_RUNTIME_GUARDS`.
  - Fixed missing allocation-failure and size-overflow checks across std modules. (4ebf236)  
    This adds validation for buffer sizes, element-count multiplication, file/image sizes,  
    handle arrays, hash-table storage, string conversion buffers, conffile line buffers,  
    circular buffers, and GOB directory data, while cleaning up partially-created resources  
    on failure.
  - Fixed `stdMath` edge cases for power, angle normalization, trigonometry, and arcsine helpers. (4ebf236)  
    This fixes zero and negative exponent handling in `stdMath_FlexPower`, rejects NaN/infinity before lookup-table indexing in angle/trig functions, preserves explicit NaN handling, and clamps arcsine inputs to avoid domain errors from small floating-point overshoots.
  - Restored recovered arithmetic order and intermediate precision in `rdVector` and `rdMatrix`, including normalization, axis-angle matrix construction, and Euler-angle extraction. (cceda7c)
  - Corrected `stdMath` inverse-trigonometric precision and third-quadrant tangent lookup, fixed angle-normalization boundaries and negative-power edge cases, and prevented overflow when damping between extreme finite values. (fda1288)
  - Fixed `stdPrintf` to preserve safely truncated messages and pass formatted output as data, preventing percent characters in file paths or messages from being reinterpreted as format directives. (f5d6320)
  - Fixed `stdFnames_ChangeExtEx` to validate path termination before scanning for an extension, preventing reads beyond unterminated fixed-size buffers. (f5d6320)
  - Fixed `stdFileUtil_FindNext` to count only successful search results, allowing a failed initial search to be retried safely. (f5d6320)
  - Fixed `stdJSON_Startup` to return failure when host services are unavailable without attempting to log through a null host-services pointer. (f5d6320)
  - Added an optional runtime guard for missing file-search result storage and made path concatenation and hash-table state checks follow the runtime-guard setting. (f5d6320)
  - Fixed `stdLinkList_AddNode` to update the successor node's `prev` pointer after insertion, preventing the inserted node's `prev` pointer from pointing to itself. (29e97f2)
  - Fixed string-table validation, EOF handling, and partial-load cleanup in `stdStrTable`. (1b7cb2d)
    The loader validates message counts, decimal fields, quoted values, duplicate keys, and the trailing `END` marker, and releases partially loaded data after parsing or allocation failures.
  - Added implementations of `AudioLib_GenerateLipSyncBlock` and `AudioLib_GetMouthPosition`, preserving the original lip-sync timeline and cross-sample decoding behavior. (0facac9)
  - Added implementations of `AudioLib_ParseWaveFileHeader`, `AudioLib_Compress`, `AudioLib_Uncompress`, `AudioLib_ResetCompressor`, `AudioLib_CompressBlock`, `AudioLib_UncompressBlock`, and `AudioLib_WVSMUncompressBlock`, completing `AudioLib`; the codec tables are now owned by the DLL, and the unit tests compare against vectors captured from the original executable. (2a0eb0f)
  - Fixed `AudioLib_WVSMCompressBlock` writing past the end of its sample bit length histograms for the sample -32768 and, with the earlier bounds fix, counting the bit lengths from 0 instead of 1, which selected different shifts than the original and produced different (larger) compressed WVSM data; it now matches the original output. (2a0eb0f)
  - Added implementations of the remaining `sithAIMove` functions (turning, movement, cliff/water checks, head tracking and the Quetz and Marduk tail animations), completing `sithAIMove`. (2a0eb0f)
  - Added implementation of `sithThing_UpdateQuetzUserBlock`, preserving the original Quetz tail follow behavior. (2a0eb0f)
  - Added capacity-aware lip-sync generation helpers to calculate worst-case output sizes and validate input/output buffer capacities. (0facac9)
  - Added implementations of `sithThing_WriteThingsListBinary` and `sithThing_ReadThingsListBinary` for world things and templates, preserving the original binary record layout and block ordering. (92660f2)
  - Fixed MSVC incremental-link PDB collisions by giving the executable a separate debug-symbol database from the DLL. (db582ba)
  - Added Unity 2.7.0 test framework dependency. (3b79a5e)
  - Added j3dcore macro tests and shared test support. (eb8bba0)
  - Added std unit tests and DirectX 6/9 system tests, including external BMP vectors and optional fullscreen tests. (db582ba)
  - Fixed constant wide-string array detection and DX6 DirectPlay session-descriptor allocation failure handling and cleanup. (db582ba)
  - Changed the JONES3D_RUNTIME_GUARDS CMake option to be disabled by default. (db582ba)
  - Added AudioLib and Sound lip-sync unit tests covering generation, lookup, caching, playback offsets, and allocation failures. (19d570c)
  - Added `AudioLib` unit tests with vectors captured from the original executable, covering the wave file header parser and the ADPCM and WVSM codecs. (2a0eb0f)
  - Added `sithAIInstinct`, `sithAIMove`, and `sithAIUtil` unit tests with vectors captured from the original executable, covering instinct registration and behavior, movement, and AI utilities. (2a0eb0f)
  - Added `sithMulti` unit tests with vectors captured from the original executable. (2a0eb0f)
  - Added unit tests for the `sithThing` Quetz user-block creation and update functions, with vectors captured from the original executable. (2a0eb0f)
  - Added `sithDSS` and `sithDSSThing` unit tests with vectors captured from the original executable. (2a0eb0f)
  - Added `smush` unit tests for the core, bitmap, stream, codec and sound areas, with vectors captured from the original executable for the assembly routines and the C modules. (2a0eb0f)
  - Added sithThing, sithTemplate, and sithVoice unit tests, including retail-generated binary vectors and allocation/I/O failure coverage. (aa4e510)
  - Added the `rdroid.Math` unit suite for vector and matrix numerical behavior, rounding, non-finite inputs, aliasing, and assertions. (cceda7c)
  - Expanded `stdMath` regression coverage with complete sine/tangent table fixtures and numerical boundary cases. (fda1288)
  - Updated `sithThing` binary serialization tests to allow a 0.00001-degree tolerance for recalculated Euler angles while retaining byte-exact checks for other fields and preserving existing golden vectors. (f4ed097)
  - Added GitHub Actions unit-test workflows for DirectX 6/9 and updated the existing CI builds to use Visual Studio 2026 with four build profiles per backend. (2868c76)
  - Fixed GitHub Actions test triggering on develop and pull requests, with separate build and test status badges for DirectX 6/9. (1026ad0)
  - Applied official 1.2 update fix to `jonesConfig_ControlToString`: key names in the control configuration dialog are now queried from the system keyboard layout with `GetKeyNameTextA` instead of a hardcoded English table. (ead3679)
  - Applied official 1.2 update fix to `jonesConfig_StoreDialog_HandleWM_COMMAND`: closing the store dialog with a balance of exactly 0 now shows the purchase confirmation instead of leaving silently. (ead3679)
  - Applied official 1.2 update fix to `jonesConfig_ShowDialogInsertCD` and `jonesConfig_InsertCD_HandleWM_COMMAND`: the cursor is hidden when the insert-CD dialog is closed from its OK/Quit handler instead of after the dialog returns. (ead3679)
  - Applied official 1.2 update change to the end credits (`JonesHud_DrawCredits`): added "Director of Sales Operations: JASON HORSTMAN" (the credits table now has 327 records) and swapped the order of `JOSH MOORE` and `HEATHER TWIST`. (ead3679)

### Engine:
  - Added check for zero size in lip sync data generation to prevent allocation errors (f79736b)
  - Added functionality to write user-mode minidump information when an unhandled exception occurs (6fc4ad5)
  - Added stack trace printing to the log when an assert error occurs (6fc4ad5)
  - Renamed developer console commands (357c287, c00c681)  
    * `interface` -> `menu`
    * `indicator` -> `hud`
  - Fixed returning correct variable in `stdControl_IsOpen` (ae3146d)
  - Refactored engine settings to use `stdConfig` module instead of `wuRegistry` (68d6e6b)
  - Fixed out of bounds write when ran out of free subtitle slots in `sithVoice_AddSubtitle` (693cbcf)
    It resolves crashes when too many subtitles are added in a short time.
  - Fixed out of bounds read in `sithVoice_Draw` (693cbcf)
  - Fixed skipping expired/empty slots and clearing correct part of pending subtitle array in `sithVoice_PurgeDrawnSubtitles` (693cbcf)  
    This resolves issues with drawing pending subtitles when `sithVoice_curSubtitleDrawIndex` < `sithVoice_numSubtitleInfos`
  - Fixed removing subtitle when stopping currently played thing voice sound in `sithVoice_PlayVoice` (4d5f54a)
  - Fixed incorrect handling of default control set (4b3ea73)
  - Fixed assigning default control set when loading control set from `kfg` file fails (d6c774c)
  - Fixed not to sync MineCar engine animation to savegame file (a6c5978)  
    This fixes dangling MineCar engine material animations when loading savegames.
  - [QOL] Replaced `timeGetTime` with high resolution timer `QueryPerformanceCounter` for better timing precision (82c8a3d)  
    This should improve timing precision for time dependent systems, especially on high refresh rate monitors.
  - [QOL] Added config option to set extra capacity for static world sprites buffer (834cb1b)
  - [QOL] Added config option to set extra capacity for world things buffer (1e4245d)
  - Added reset of `sithPlayerControls` internal state upon open of game (4a1721e)
  - Fixed collision physics calculations between 2 things where incorrect absolute value was applied over total impact speed made it always positive value (41327cb)
  - Fixed incorrect absolution of total traveled distance in `sithCollision_MoveThing` (41327cb)
  - Refactored cog module to use size `sizeCogs` value rather than value of`numCogs` when allocating world cog array (81ffc09)
  - Reverted commit `2a757af` which introduced QOL for removing loop play flag from sound classes upon load (e73c4fe)  
    Apparently this flag is needed in many cases (e.g.: path moving thing).  
    This change reverts sound class play logic back to original,  
    and the buggy sound class files can cause sound buffer to fill up. (e.g.: in aetherium level there are some creatures with loop flag for move soundfx)
  - [QOL] Increased the sound buffer for simultaneously played sounds to 512 (e73c4fe)
  - Added new exponential and logarithmic modes for sound falloff by distance to software mixer, complementing the existing linear mode (0c41b49)  
    These new modes provide more realistic sound attenuation options:
    * **Exponential**: Sharper drop-off for rapid volume reduction over distance.
    * **Logarithmic**: Smoother transitions for gradual volume reduction.  

    The sound falloff mode can now be configured in engine config file.

  - Added extra check for null parent pointer on polyline update (83d50f1)
  - Refactored the minecart turned on/off state effects and unified them under the `sithPhysics` module (f70d670, b6f081a)  
    This change consolidates the logic previously spread across `sithVehicleControls` and `sithPlayerControls`.
  - Fixed orbital camera focus thing when player enters vehicle (c0becd1)
  - Implemented animation playback speed control, allowing animations to be sped up or slowed down (8e42cfe)
  - Improved AI actor pathfinding behavior when reaching a cliff (41a4b6e)
  - Implemented playback speed control for puppet mode animations (0bdc507)
  - Fixed notifying underwater thing that goal is unreachable when it hits floor surface (e3eb556)  
    This fix prevents potential underwater thing to get stuck at the floor surface indefinitely while trying to reach its goal position.  
    e.g.: shark in lagoon level might get stuck in sand floor surface.
  - Fixed COG script message type in COG execution error log (5d64205)
  - Added new water surface & position search collision function `sithCollision_FindWaterSurface` (c6b55b9)
  - Fixed potential division by zero in `rdMatrix_BuildFromVectorAngle34` when input vector's `z` component is not correctly normalized (88700c1).  
    Previously, incorrectly normalized `z` values could result in division by zero, producing NaN values.  
    This resolves numerous issues where due to float type precision error the `z` value was close to +-1.0f.  
    Most notably this fixes sprite rendering issues where rotated sprite vertices could result in NaN values,  
    causing sprites to fail to render visually.
  - Fixed puppet active animations are no longer removed when performing a 2m climb move in normal move mode. (1532c06)  
    Resolves issue where active puppet animations (e.g., weapon armed) were removed after a 2m climb animation in normal move mode.
  - Updated camera switch control function to `SITHCONTROL_CAMERAMODE` (b5da9a3)
  - Increased renderer thing collection distance to 160m (cd3ef85)  
    This change increases the maximum distance at which objects are collected for rendering from 80m to 160m,  
    which fixes rendering issues where distant objects were incorrectly culled.  
    e.g.: sun sprite in Meroe level.
  - Added separate light collection distance (cd3ef85)  
    This change increases the maximum distance at which dynamic lights are collected for rendering.  
    Substantially resolves issues where distant lights would flicker at different camera angles due to being culled prematurely.
  - Implemented new BFS algorithm for culled-sector traversal for thing and light collection (efc861e)
    Introduced an optional BFS-based algorithm for building visible thing sector list and collecting dynamic lights.  
    The BFS traversal improves upon the legacy order-dependent DFS-like approach and  
    enables multi-path propagation through already visited sectors (previously limited  
    to a single traversal path).  

    When enabled, this prevents missed lights and objects, fixes traversal-order-dependent  
    artifacts such as dynamic light flickering (e.g. in the Babylon level), and ensures  
    consistent thing/light collection up to the configured maximum distance.  

  - Fixed normalizing camera orient matrix in `sithCamera_Update` (a96f610)
  - Fixed potential game crash when weapon fire position has NAN value (3831043)
  - Fix missing dvec reset in thing orient matrix (a8e0432)  
    Clears the orient matrix translation component after inversion to ensure it  
    remains rotation-only. Prevents translation state leakage that could cause incorrect world-space  
    transforms. Fixes rare but persistent transform errors that could propagate  
    across frames, especially for non-rendered things.
  - Added optional external material loading during CND parsing (c012b07, f8c3e94)  
    Adds support to load materials from external files or GOB resources first  
    while parsing the materials section in CND files. This enables modding  
    without modifying original level files and preserves the original CND  
    material behavior when external assets are unavailable.
  - Added optional external keyframes loading during CND parsing (c012b07)  
    Adds support to load keyframes from external files or GOB resources first  
    while parsing the keyframes section in CND files. This enables modding  
    without modifying original level files and preserves the original CND  
    keyframe behavior when external assets are unavailable.
  - Fixed stale sprite/actor mesh attachments by validating the attached thing type/render type  
    before using its model matrix and clearing invalid attach info. (a30aa30)
  - Fixed DSS savegame block validation in `sithGamesave` to reject oversized blocks before reading into the fixed message buffer (8cf0d99)
  - Fixed `sithGamesave` save/restore error paths to close files, restore output stream state, and run normal cleanup after failures (8cf0d99)
  - Fixed `ThingFullDescription` restore in `sithDSSThing` to validate serialized thing types, template indices, path frame counts, swap entry counts, model references, and polyline data before use (6fa2af9)
  - Fixed puppet DSS restore in `sithDSS` to validate serialized arm modes, move modes, track counts, major modes, and submodes before indexing puppet mode tables (6fa2af9)
  - Hardened NDY sector and surface loading by validating serialized sector vertices, surface ranges, adjoins, face vertices, and texture vertices before pointer conversion.  (73819a9)
  - Initialized Sith intersection hit type defensively before collision result handling. (b4cc752)
  - Fixed fixed-size path extension handling in `jonesConfig`, `JonesMain`, `sithMain`, and `sithModel`. (9a9deab)  
    Savegame, static-level, level lookup, autosave, and hi-poly model paths now use bounded extension replacement when adding `.nds`, `.cnd`, `.ndy`, and `.3do` extensions.
  - Fixed `JonesFile_FileSeek` return value for GOB-backed files. (ec214c1)  
    `stdGob_FileSeek` returns `1` on success, but the Jones file host service expects `0` on success.
  - Fixed DSS puppet status restore to bounds-check puppet submodes before indexing the puppet mode table. (3338212)  
    This prevents malformed or invalid puppet status messages from reading outside `pPuppetClass->aModes`.
  - Fixed joystick button and POV classification macros in `stdControl` to respect the interleaved control-ID ranges of each joystick. (a8be92d)
  - Fixed DX6 input timing to avoid division by zero when consecutive reads occur within the same millisecond tick. (a8be92d)
  - Fixed DX6 axis and key validation by stripping axis flags before table lookup, rejecting malformed key events and invalid joystick indices, and adding optional runtime guards for key reads and axis registration. (a8be92d)
  - Fixed DX6 mouse Y-axis registration to use its own configured range instead of the X-axis range. (a8be92d)
  - Fixed DX6 control initialization and polling error paths to release DirectInput after failed device enumeration, skip uninitialized input devices, and continue polling other joysticks after a device error. (a8be92d)
  - Fixed DX6 mouse buffer-overflow recovery to use immediate button data only after a successful state read, and preserved separate read and reacquisition errors in diagnostics. (a8be92d)
  - Added optional runtime validation of actor/player thing types before updating voice lip sync. (4e4b5aa)
  - Fixed lip-sync output buffer overflow in `Sound_GenerateLipSync` by replacing the fixed 8192-byte stack buffer with a checked worst-case heap allocation. Highly variable audio could exceed the old buffer after about 34.1 seconds at 60 Hz; repeated mouth states could allow longer audio. (e472b74)
  - Fixed compressed lip-sync generation to reserve and initialize PCM padding for cross-sample decoding and odd-length analysis frames, preventing reads past the temporary decompression buffer. (e472b74)
  - Fixed lip-sync allocation-failure handling and cleanup, publishing cached data only after successful generation and returning neutral mouth coordinates on failure. (e472b74)
  - Fixed overflow-prone playback-time and end-of-audio calculations in `Sound_GenerateLipSync` while preserving the original 25-millisecond end margin. (e472b74)
  - Fixed DX6 DirectPlay host-session creation to mark successful sessions active instead of setting the host flag twice. (f657a7c)
  - Fixed uninitialized DirectPlay recipient and player IDs being used after failed receive or player-creation calls. (f657a7c)
  - Corrected DX6 DirectPlay receive-length handling to use a `DWORD` API value while preserving the `size_t` caller interface. (f657a7c)
  - [QOL] Increased the maximum thing capacity from 2,304 to 16,384 while retaining the original 2,304 limit when QOL improvements are disabled. (92660f2)
  - Removed registration of the additional COG functions `DebugPrint`, `DebugFlex`, `DebugInt`, `DebugVector`, `DebugLocalSymbols`, `DebugWaitForKey`, `EnablePrint`, and `IsPrintEnabled`, introduced in v0.3, to preserve retail savegame compatibility. (3f2fdc7)
    This preserves the script-local symbol counts and ordering used by positional COG state restoration.
  - Fixed overlapping COG stack shifts on overflow by using `memmove` in `sithCogExec_PushStack`. [PR #55](https://github.com/smlu/OpenJones3D/pull/55)
  - Added an optional runtime guard in `sithCamera_Update` to skip cinematic camera updates while either focus thing is missing. [PR #54](https://github.com/smlu/OpenJones3D/pull/54)
  - Fixed an out-of-bounds write in `sithEvent_ResetFreeBufferTable` that could cause startup hangs in optimized Clang builds. [PR #45](https://github.com/smlu/OpenJones3D/pull/45)
  - Implemented the remaining mine car track and jeep physics functions in `sithPhysics`. [PR #51](https://github.com/smlu/OpenJones3D/pull/51)
  - Applied official 1.2 update fix to `sithCamera_SetCameraCanvas`: changing the canvas resets the focus interpolation of the external camera so the camera focus is re-initialized. (ead3679)

### Graphics:
  - Fixed an issue where active textures used in the current render frame were being removed from the cache prematurely in low VRAM situations (f37ecb7)
    Fixes issue [#28](https://github.com/smlu/OpenJones3D/issues/28)
  - Fixed missing alpha lerp & fixed minor bugs in `rdClip_Face3T` clip function (a8b6907)
  - Renamed function `rdClip_QFaceW` to `rdClip_QClipFaceW` (7c87a38)
  - Added new clipping function `rdClip_QClipFaceT` from debug version (7c87a38)
  - Fixed vertex intensities and minor bugs in `rdPrimit3_ClipFace` clip function (b87f3b9)
  - Implemented basic HLSL shader system with support for VBO & IBO (fb26728)
  - Fixed selecting first HAL display device in developer dialog (6a1551e)
  - Renamed `rdCamera.orient` field to `rdCamera.viewMatrix` (5382bba)
  - Fixed resetting cached mipmap filter on std3D init/close (7eee500)  
    This resolve issue with mipmap filter not being set when `std3D` is reopened (changed display settings).
  - Changed default mipmap filter to trilinear (b2a322e)
  - Added support for anisotropic texture filtering (737d83c)
  - Added support for MSAA anti-aliasing (9a1bc12)
  - Added auto generation of mipmap texture chain (b7e7273)
  - Fixed normalizing calculated right & up dir vectors for type 2 sprite in `rdSprite_Draw` (120a6f2)
    This corrects the size of rendered type sprites, especially when sprite is on uneven surface.
    e.g.: raft row sprite on uneven water surface.
  - [QOL] Wrapped all improvements to DirectX 6 implementation of `std3D` & `stdDisplay` in QOL macro (ba404fe)  
    This allows compiling these 2 modules to the original state when QOL is disabled.  
    i.e.: 16 bpp textures, not VSync disable option, no anisotropic texture filtering and default bilinear filtering.
  - Fixed selecting display device when setting default video mode (dcd8962)  
    This was vanilla engine bug where no display device was selected resulting in game reporting no 3D cards found.
  - Fixed water ripple position to be placed slightly above water surface in `sithFX` module (fa7dbf6)  
    Originally there was a bug where water ripple was placed slightly below water surface causing ripple to be clipped.
  - [QOL] Enhanced raft wake fx (929c21d, 26f277f)
  - Increased the max collection distance of things to be rendered from 8.0 (80m) to 16.0 (160m) (0bd7b35)  
    Fixes rendering glitches where objects were prematurely culled while still visible in camera view.
    e.g.: sun sprite in Meroe level.
  - Fixed weapon fire flash FX by correcting the light range and added config options (5453817)
  - Added new texture-tiling render option to `rdPolyline` module (c947bd9)
  - Fixed texture tiling on rope and metal-wire polylines by hardcoding textures that need UV tiling (12419d0, abf4b32)
    This fixes rope polyline texture issue in river level and issue with texture tiling for elevator metal wire in volcano level
  - Added new texture-rotate render option to `rdPolyline` module (281620c)
  - Added new red rear light attached to minecar when car is turned on (f70d670)
  - Fixed the minecart rear light polygon effect to appear turned off when the cart is not running (f70d670, 26ef2e8)
  - Fixed the minecart front light polygon effect to appear turned off when the cart is not running (f70d670, 26ef2e8)
  - Fixed issue with dynamic light of static minecar (797251c, 26ef2e8)
  - [QOL] Implemented turn movement animation playback for water surface movement (ba57877)
  - Fixed water ripple creation on the water surface (18e09d5)  
    The engine previously offset ripple positions at a fixed distance from the thing position,  
    which could cause ripples to appear incorrectly above or below the water surface.  
    This was particularly noticeable during actions like climbing out of water.  
    Ripples now spawn precisely at the water surface level.
  - Added new text rendering functions that support font size scaling (0c97fa8)
  - Refactored and Redesigned HUD and inventory menu UI (96d430b, efc861e, ea0d1ad, f0dad58)  
    * Adjusted HUD indicator scaling for improved visibility.
    * Repositioned and resized the endurance indicator.
    * Redesigned the inventory menu:
      - Scaled down item elements for better clarity.
      - Increased column size for improved organization.
      - Smoothed item movement animations using smooth damp interpolation.
      - Added ambient theme music that plays while the inventory menu is open.
    * Exposed HUD and menu constants to a config file for customization.
  - Fixed actor headlight position (b647d11, a589b92)  
    The headlight offset was incorrectly transformed to world space by applying `actor.orient.dvec` in the calculation.  
    This caused the headlight to be mispositioned when `dvec` was not zero and could cause light flickering issues.
  - Fixed actor head light range (b647d11)  
    The actor light min/max range were incorrectly assigned to the head light min/max range fields  
    in the process of culled sector collection. Now the head light range is correctly set to the alpha field of it's color.
  - Fixed actor head light not to lit when actor has invisible flag set (a589b92)  
    This prevents actor head light from being rendered when the actor is invisible.
  - Added new HD HUD indicator textures [PR #38](https://github.com/smlu/OpenJones3D/pull/38)
  - Hardened KEY, MAT, and 3DO loading with serialized index checks, texture/mip validation, corrected allocation sizes, and safer face token parsing. (872c3c1, b6132e4, 229f4c2)
  - Fixed clipped Gouraud face intensity interpolation (OpenJones3D bug) (ed059c7)
  - Fixed MAT loader error cleanup so failed cel reads, mip validation, or color conversion release partially created mip buffers correctly. (e3a9c15)
  - Fixed advanced display settings rasterizer selection to read from the rasterizer combo box instead of the 3D device combo box. (8235ece)
  - Fixed false graphics restart prompts when confirming advanced display settings without changing the performance level. (8235ece)
  - Fixed low-bit RGB and alpha expansion in `stdColor`, including 1-, 2-, and 3-bit channels, by repeating source bits without negative shift counts while preserving existing RGB565 upscale results. (f5d6320)
  - Fixed `stdColor_CalcColorBits` to return zeroed fields for empty masks instead of looping indefinitely. (f5d6320)
  - Added a debug assertion and optional runtime guard for BMP export of software VBuffers without pixel memory. (f5d6320)
  - Fixed DX6 graphics startup and failed-open cleanup to release partially initialized Direct3D and DirectDraw resources, and stopped treating COM reference counts returned by `Release` as HRESULTs. (4faef7c)
  - Fixed DX6 display device bounds and mode lifecycle handling, including fullscreen failure cleanup, desktop restoration before leaving exclusive mode, and correct windowed-mode failure reporting. (4faef7c)
  - Fixed DX6 VBuffer allocation cleanup, Z-buffer replacement and attachment cleanup, and back-buffer and clipper reference leaks. (4faef7c)
  - Corrected DX6 software pixel fills to repeat complete 16-bit and 32-bit pixel values, matching the original DWORD-fill semantics instead of repeating a single byte. (4faef7c)
  - Fixed nested DX6 hardware VBuffer locks to hold one DirectDraw surface lock until the final unlock and clear the transient pixel pointer afterward. (4faef7c)
  - Fixed DX6 back-buffer device-context retrieval to return the context only when DirectDraw reports success. (4faef7c)
  - Fixed DX6 texture uploads to respect source row sizes and signed surface pitch, resize matching source and destination mip levels, and release locks and COM references on failure. (4faef7c)
  - Fixed DX6 untextured draws to explicitly unbind the previous texture and keep the cached texture pointer consistent with device state. (4faef7c)
  - Fixed DX6 texture-filter selection to check magnification and minification capabilities independently. (4faef7c)
  - Fixed DX6 depth-format enumeration to accept compatible combined pixel-format flags and texture-format enumeration to bound the count by array entries rather than bytes. (4faef7c)
  - Added read-only DX6 back-buffer access for readback without requesting write-only DirectDraw locks. (4faef7c)
  - [QOL] Improved DX6 RGB565 component expansion using bit replication while preserving the original conversion when QOL is disabled. (4faef7c)
  - [QOL] Updated DX6 anisotropic filtering detection and reporting to require matching filter capabilities and a usable anisotropy level. (4faef7c)
  - Fixed DX9 fullscreen mode setup overwriting advertised video modes when the runtime promotes the created surface format, preserving the available modes for later selections. (ec573c8)
  - Fixed an out-of-bounds read after the last polygon in `rdCache_SendFaceListToHardware`. [PR #52](https://github.com/smlu/OpenJones3D/pull/52)

### Game play:
  - Fixed bug in `sithPlayer_Update` where force move animation could be stopped when required distance to move was almost zero (127aa92)
  - [QOL] Enhanced whip-swing movement to stop animation early and make Indy fall when landing on non-solid surfaces (i.e.: mid air) (8a2548c, b4100ab)
  - [QOL] Enhanced smooth transition of idle camera to external camera (572aaec)
  - Fixed ledge detection (32acc4c)  
    This fixes detection of ledges positioned 0.2 units (2 meters) from the ground.  
    Fixes issue [#20](https://github.com/smlu/OpenJones3D/issues/20)
  - [DX9] Implemented XInput API for game pad controllers (f4a6e61)
  - Added `speedrun` build option to enable vanilla engine quirks and bugs that can be leveraged in speedrun gameplay [PR #23](https://github.com/smlu/OpenJones3D/pull/23)
  - Fixed minor MineCar bug when player is trying to unborad left or right side of car and unboarding is blocked (307691c)
  - [QOL] Fixed dying thing to not change it's puppet mode to swim when entering water (85abbe6)  
    This prevents dead things from playing swim idle animation when dead thing falls into water.
  - [QOL] Enabled jeep exhaust smoke fx (c889ecb)
  - Fixed Infinite loop bug in `sithCogFunction_CopyPlayerHolsters` function (51180ef)
  - Fixed end position in strafe move collision check and reduced the collision search radius (20f2573)  
    This fixes Indy to be able to strafe move when facing tilted surfaces, e.g., when standing at the start of the slope
  - Added a customizable auto-aim reticle (485de86)  
    The reticle design was inspired by the N64 port of the game and The Legend of Zelda: Ocarina.
  - [QOL] Added smooth damp interpolation for twisting actors' aiming joints (301fe1f)  
    This improves the fluidity and realism of animations during auto-aiming.
  - [QOL] Added blood splatter effect when actor is hit by a weapon thing (51ec333, 02578a2)  
    This extends the existing blood splatter effect (originally only triggered on actor death)  
    to spawn every time an actor is hit by a weapon.
  - [QOL] Added sound effects for projectile impact collisions with world surfaces (51ec333)  
    This enhances gameplay feedback by playing appropriate sounds when projectiles collide with level surfaces, such as walls or terrain.
  - [QOL] Enhanced sound effects for projectile impact collisions with cog thing (51ec333)  
    This adds projectile impact sound fx fpr cog things flagged as snow, earth or wood. (07cecb3, 2aaa779)
  - Fixed an issue where the player's move status was not set to falling when a roll move ended in mid-air (ca74780)  
    This resolves a glitch where the player could initiate unintended actions (e.g.: jump, backward move, chalk draw) after a roll, allowing slow-fall exploits.
  - [QOL] Implemented climb move speed boost when "run by default" is enabled or the run key is pressed (9845bde, bc1fd0f)
  - [QOL] Added underwater swim boost mechanic (af0516e)  
    Pressing the run/boost key while underwater triggers a 3-second speed boost at the cost of endurance penalty
  - Fixed `user0` message not being sent to the master COG on game restore from savegame when `SITHDEBUG_INEDITOR` flag is set (7896215)  
    Previously, the engine would incorrectly send the `user0` message during savegame restoration,  
    causing the intro cutscene to play even when the `SITHDEBUG_INEDITOR` flag was set.  
    This fix ensures the message is suppressed in this scenario, preventing unintended cutscene playback.
  - Fixed `fixme` console command to restore player floorstick physics flag and stop forcemove animation on game restore (00ac4c2)
  - Players can now climb 1m and 2m thing objects or surfaces while carrying a weapon (482be1c, 4586a8c)
  - Fixed an issue where the walk animation would incorrectly persist during jumps (b990683)
  - Increased floor item search radius by 20% (0429f98)
  - Prevented playing climb-pullup animation when movement could be blocked (144d684)
  - Fixed not to play climb left/right animation when found climb surface is currently attached surface (c0b8367)
  - [QOL] Enabled mounting climb surface while walking/running (8e1f3e3)
  - Applied official 1.2 update fix to `sithPlayerControls_ProcessPushPullMove` (part of `sithPlayerControls_ProcessGeneralMove` in the original): the collision check that decides whether the Marduk statue (`2marpushstatue`) can be pushed or pulled starts 0.05 lower. (ead3679)
  - Applied official 1.2 update fix to `sithWeapon_ProcessWeaponControls`: activating the whip also clears the deactivated player weapon id. (ead3679)
  - Applied official 1.2 update fix to `sithActor_DamageActor`: the player no longer plays a damage sound when damaged by itself with damage types `0x1000`, `0x2000` or `0x4000`. (ead3679)
  - Applied official 1.2 update fix to `sithWhip_CreatePlayerWhip`: the whip thing pointer is cleared when the whip template or the player hand mesh is missing, instead of keeping its previous value. (ead3679)

## v0.3.1
### General:
  - Fixed radius of fading plate 3DO models (5d705fb)
  - Codebase update and cleanup (bf2c4f7)
  - Fixed bug calculating time delta when path move thing is blocked (f361b65)
    This fixes the bug where another thing object blocks the path of path moving objects, causing them to continue moving indefinitely as long as the path is blocked.
    e.g.: pressed button moves out of socket if player blocks its path when the button moves to initial position.
  - Fixed incorrect usage of enum flags (918bcee)
  - Added define guard for `STRICT` macro to prevent redefinition warnings (1b0e597)
  - Fixed incorrect enumerator names enum `SithCollisionType` (f2cbab2)

## v0.3
### General:
  - Fixed various bugs
  - Fixed game crash on save game restore when an object is attached to a non-primary mesh face of a 3D model (45c8065) 
  - Fixed hiding console on cutscene start (27ca92b)
  - Fixed light range in `ThingLight` / `SetThingLight` COG functions (e9d4167)  
    This fix ensures that the light range is correctly set when the COG function is called.  
    Fixes light flickering bug when camera is facing and is near the light source.
  - Fixed casting float to int (0ada120)  
    This fix ensures that:
    * The correct integer values are popped from the COG execution stack.
    * AI instinct parameters are correctly parsed when the AI class is parsed.
  - Added developer COG verbs (33f8f9d)
  - Added error log when popping invalid string from COG stack (34c9e20)
  - Rename debug mode flag `SITHDEBUG_AILOOK_FOR_TARGET_DISABLED` to `SITHDEBUG_AINOTARGET` (53b9091)
  - Changed argument order of debug print COG functions (a80ed30)  
    Also changed the log level to debug.
  - Added programs `yacc` & `flex` (d6f5be6 + b669ca8)
  - Fixed yacc initial line number at the start of code parsing. (232f268)  
    This fixes line number in log when error is encountered.
  - Fixed bug in multiple COG thing functions (`sithCogFunctionThing` module) where a return value  
   was not pushed to the execution stack on error. (e9d4167)  
    This fixes corruption of the COG's execution stack when an error occurs.
  - Added new `rdVector` arithmetic functions (c4c8ee5)
  - Fix null pointer dereference && infinitive loop in `sithAnimate_BuildScrollFaceRotate`, `sithAnimate_PushItem`, `sithAnimate_PullItem`, `sithAnimate_UpdatePushItemAnim` and `sithAnimate_UpdatePullItemAnim` (70cf7bf)
  - Fixed handling division by zero in `sithAnimate_StartSpriteSizeAnim` & `sithAnimate_StartThingMoveAnim` (f5dc718)
  - Altered the `AnimateSpriteSize` COG function to return -1 when deltaTime is 0. (039a227)  
    This change prevents unnecessary animation creation, thereby saving animation slots.  
    The function now returns -1 to the script when the sprite size is set instantly but no animation is created,  
    whereas previously, -1 was returned only on animation creation errors.
  - Fixed deterministic restoration of 3D sound handles from savegame file and prevented sound handle collisions (6c3acc4)  
    * Recalculates original handle entropy from saved handle before playing or loading sounds.
    * Ensures restored handle entropy never falls below the highest handle used during restore to prevent handle collision.
    * Prevents handle collisions that could swap playing sounds and cause looping sounds to stick at the player's position.
    * Ensures restored 3D and far playing sounds have exactly the same handles they had when the sound state was saved.  
    This fixes issues with COG scripts that store sound handles in variables.  
    Previously, restored sounds had different handles than when they were saved, which potentially broke script logic.
  - [QOL] Removed the loop flag from sound modes (2a757af)  
    This prevents repeated accumulation of the same sound in sound buffer, ensuring the buffer doesn't fill up and preventing new sounds from playing.  
    *Note, marked as QOL because this issue becomes most relevant when QOL for looping far sound is in place.*
  - [QOL] Increased max number of simultaneous playing sounds to 128 (d8fdedc)
  - Fixed OOB bug in command line level selection (24ab38b)
  - Added level related hardcoded constants (fedb5bf)
  - Fixed resetting IMP fire state, player visibility, and disabling of swimming inventory on system close (645471a)
  - Added new system COG functions:
    * `DebugVector` (eb860f8)
    * `EnablePrint` (32763c2)
    * `IsPrintEnabled` (32763c2)
    * `DebugPrint` (33f8f9d)
    * `DebugFlex` (33f8f9d)
    * `DebugInt` (33f8f9d)
    * `DebugLocalSymbols` (33f8f9d)
    * `DebugWaitForKey` (33f8f9d)
    * `sithSprite` (3f0d87f)
    * `sithParticle` (3f0d87f)
    * `sithPathMove` (8ba32fb)
  - Implemented `Print*` Cog functions (33f8f9d)
  - Implemented sound save & restore functions (4ab0c6f)
  - Implemented modules:
    * `sithConsole` (7879d45)
    * `sithCommand` (4ec4941)
    * `sithCogFunction` (33f8f9d)
    * `sithCogFunctionSector` (e46c2ab)
    * `sithCogFunctionSurface` (40b6d38)
    * `sithCogFunctionSound` (2df2214)
    * `sithAI` (ca79900)
    * `sithAIAwareness` (d7f822f)
    * `sithAIClass` (d7f822f)
    * `sithPuppet` (a68d1a7)
    * `sithTemplate` (a53d895)
    * `SoundDriver` (0530afe)
    * `sithSoundClass` (3d2d82d)
    * `sithCogFunctionAI` (f6c8fb8)
    * `sithSound` (5bbb9eb)
    * `sithExplosion` (d15ac1c)
    * `sithCogParse` (b669ca8)
    * `sithCogYacc` (b669ca8)
    * `sithCogFunctionPlayer` ([PR#19](https://github.com/smlu/OpenJones3D/pull/19))
    * `sithCogFunctionThing` ([PR#19](https://github.com/smlu/OpenJones3D/pull/19))
    * `jonesConfig` ([PR#21](https://github.com/smlu/OpenJones3D/pull/21))
    * `sithWorld` (85a9ebe)
    * `sithOverlayMap` (967e433)
    * `sithAnimate` (ef93c3c)
    * `sithGamesave` (3dc6ee4)
    * `sithDSSCog` (0b8f620)
    * `Sound` (664b8f8)
  - Added `Sound_GetAllInstanceInfo` & `Sound_SoundDump` functions (8654185)
  - Added `stdConffile_GetWriteFileHandle` function (cee02bd)
  - Fixed bug to correctly update key press state in `stdControl_ReadAxisAsKey` function (1ab4c44)
  - Refactored `stdControl` module (fc4060c)
  - Fixed bug to correctly obtain the file handle when opening a savegame file for reading and writing (a90a59d)
  - Added devmode logic to `sithConsole` module (57b685b)  
    This enables commands flagged with `SITHCONSOLE_DEVMODE` flag to be available only
    when console flags have `SITHCONSOLE_DEVMODE` set.
  - Added devmode console commands:
    * `jumplevel` (e59ffab)
    * `radius` (e59ffab)
    * `pvs` (e59ffab)
    * `nextlevel` (e59ffab)
    * `endlevel` (e59ffab)
    * `restart` (e59ffab)
    * `sounds` (e59ffab)
    * `devmode` (e59ffab)
    * `ineditor` (e59ffab)
    * `money` (1e9a47f)
    * `interface` (1e9a47f)
    * `indicator` (1e9a47f)
    * `invul`, `wuss`, `ouch`, `warp`, `jump`, `imp1`, `imp2` (9d399b0)
    * `imp3`, `imp4`, `imp5`, `fly`, `players`, `ping`, `kick` (9d399b0)
    * `tick`, `session`, `electroman`, `trackshots`, `caminfo` (9d399b0)
    * `fov`, `tj`, `weapons`, `help`, `disableai`, `notarget` (9d399b0)
    * `disablepuppet`, `cogtrace`, `coglist`, `cogstatus` (9d399b0)
    * `noaishots`, `aistatus`, `ailist`, `cogpause` (9d399b0)
    * `pauseallcogs`, `matlist`, `activate`, `slowmo` (9d399b0)
    * `stopsound`, `wpdraw` (9d399b0)
    * `noclip` (2d9f47a)
    * `print` (44e28c5)

### Display & Render:
  - Added support for display resolutions higher than 2048-pixel (6f9db7e)
  - Fixed bug rendering ceiling sky (2a200d5)
  - Fixed thumbnail rendering in save game dialog (c7bb134)
  - Fixed thumbnail rendering in exit dialog (b64fb63)
  - Increased size of game save/load dialogs (ce321bb)
  - Changed the native open file dialog for game save dialog (5871f09)
  - Implemented the top layer of the game save dialog, resulting in a dialog style update (f38ff8a)
  - Fixed incorrect scaling & positioning of dialog controls with nested child windows. (50a3f83)  
    This fixes positioning of lists in Indy's trade post and key config dialogs.
  - Increased font size for all GDI dialogs (d1a09a0)
  - Added scaling for embedded dialog icon(s) (d1a09a0)
  - Increased size of exit dialog icon (fc92734)
  - Implemented chapter completed dialog (8ceab2c) 
  - Fixed rendering of IQ points in chapter completed dialog (8ceab2c)
  - Implemented Indy's trading post dialog (a8a32ff)
  - Fixed column padding in trading post dialog (a8a32ff)
  - Increased the size of store item icon to 48 (a8a32ff)
  - Fixed drawing 2D line to 24 BPP & 32 BPP video buffer (81b4bc7)
  - Fixed the alpha value of the health indicator on the first run and when the screen resolution changes (e32a52d)
  - Fixed the hardware-accelerated drawing of 2D lines (5a63bc7)  
    Subsequently, this fix addresses the drawing error of level wireframe geometry on the overlay map

### Game play:
  - [QOL] Fixed removal of loop-playing far sound. (2a25add)  
    This ensures the loop-playing sound continues to play when the listener comes in sound hearing range.
  - Fixed submersion of dead thing in cold-water/lava (18d828d)
  - Fixed mouse sensitivity when in-editor mode (d25081f)
  - Added mouse button actions for fire/activate, jump, weapon toggle, and weapon selection when in-editor mode (d25081f)
  - Restricted developer/debug control keys to in-editor/dev mode only (d25081f)
  - [QOL] Fixed stop looping far sound when volume is below threshold (5a169d7)
  - Fixed playing far sound on sound restore from savegame (b8a82d4)
  - [QOL] Improved AI controlled actor movement at cliff edges (8ed5690)  
    Enhanced the AI actors's behavior when reaching cliff edges. Previously, AI actor would perform a 180-degree turn followed by a random 60-degree movement in new direction. Now, it performs a random 60-degree movement based on its prior direction, resulting in more natural and predictable navigation.
  - [QOL] Fixed AI collision deadlock on predefined paths (49ef284)  
    Two AI actors that collided head-on traversing a predefined waypoint path previously entered a "dancing" loop as they continuously attempted to pass each other. Now, upon detecting a collision, each actor randomly adjusts its direction by 0–45° in its current movement direction, enabling them to maneuver past one another.
  - [QOL] Fixed an issue with falling velocity during jump-rollback movements (c1673ac)  
  Originally, when player performed a jump-rollback, the fall velocity was incorrectly reset to 0, allowing them to drop from dangerous heights without taking damage. Now, the fall speed is properly maintained.

## v0.2
### General:
  - Fixed various bugs
  - Fixed floating point precision bug in `rdVector` & `rdMatrix34` functions (3b800ad)
  - Made OpenJones3D binaries portable by adding absolute resource dir path to JonesFile VFS (fca6ef2)  
    This change allows binaries to be placed in any arbitrary location, eliminating the requirement for a Resource folder.
  - Fixed typo in framerate output text (47537aa)
  - Fixed initializing and clearing resource array on `JonesFile_Close` (47537aa)
  - Fixed the invocation of `jonesString_GetString("JONES_STR_LOADERROR")` on every call to `JonesMain_ProcessGamesaveState` when there is no load error or the game is not being restored (47537aa)
  - Fixed error text when it was cached by `jonesString_GetString` in call to `JonesMain_LogErrorToFile` (485d553)
  - Changed the location of `JonesError.txt` to be always written in current working directory instead of installed path (485d553)  
    This change resolves a potential fatal error that could occur when writing the error log due to the registry system failing to startup.
  - Changed warning log to output to console or file (dcd3015)
  - Made console log output colorized (dcd3015)
  - Added debugger log output (dcd3015)
  - Removed material buffer size constraint when loading material section form NDY level file in `sithMaterial_LoadMaterialsText` (dcd3015) 
  - Fixed potential infinitive loop bug when .uni file is missing line break at the end of file (6b71793)
  - Implemented `sithSurface` module (b448041)

### Display & Render:
  - Fixed scaling of color component when converting pixel data row in `stdColor_ColorConvertOneRow` (9e6ba77)
  - Changed default engine texture format to 32 bit from 16 bit (249a416)
  - Removed support for 16 bpp textures (3152496)
  - Increased `rdCache` vertex buffer size to 32768 * 64 (25ceaba)
  - Increased `rdModel3` (.3DO) mesh constraints based on `rdCache` constraints (a008386)
  - Increased max no. of sectors in camera view to 4096 (b448041)
  - Increased max no. of thing with sectors to 8192 (b448041)

### Game play:
  - Changed to by default play the higher resolution intro movie (800x600) (ffa2e9d)
  - Fixed retrieving model by index number when loading savegame (669904d)  
    This change adds temporary wrapper function `sithModel_GetModelByIndexWrap`.
  - Added support for 24/32 bit textures to CND cnd file format  (91d0a87)
  - Changed how developer dialog discovers level files (30630d1)  
    Now dialog first looks for ndy folder in current working directory, and if found searches for level files in that folder.  
    If ndy folder is not found the dialog checks for level files in `Install Path\Resource\ndy`.
  - Fixed searching for ndy level file when corresponding cnd file is not found (5e64e5b)  
    When game progresses to the next level this enables using ndy file for original levels when the corresponding cnd file is not found
  - Enabled weapon COG functions in devmode (a9cbc0b)

### HUD:
  - Fixed drawing of horizontal wall line (8046835)

## v0.1
### General:
  - Fixed minor bugs
  - Improve game loading times by disabling VSync and blt frame buffers instead of flip.
  - Changed DPI awareness to per monitor aware v2
  - Added check for NAN value of provided angle in `stdMath_SinCos`
  - Fixed issue with float precision in `stdMath_NormalizeAngle` which could result in angles larger than 360 degrees.  
    This fixes array out of bound read in `stdMath_SinCos`, which fixes random crash when opening inventory menu  
    or calling COG function `JonesInvItemChanged` from script.
  - Fixed deleting hdc on pixel data read error in `stdBmp_Load`
  - Fixed reading/writing 24 bpp pixel from bytes in `stdColor_ColorConvertOneRow`.
    This fixes conversion of 24bit RGB image.
  - Fixed exit code (0) when app successfully exits
  - Fixed infinitive loop when call to `wkernel_pfProcess` returned value other than -1, 0 or 1 (`wkernel_Run`)
  - Fixed copying full pixel data row from source mipmap in `std3D_AllocSystemTexture`. Originally was fixed to 16 bpp row.
  - (`JonesFile`) Fixed path buffer size to 128 chars, was 48 chars
  - (`JonesFile`) Fixed writing to file by using correct file write function in `JonesFile_FilePrintf`
  - Added bounds check for number of animating joints when loading keyframe from *.key file
  - Fixed a bug in sound compression where clipping of the audio waveform occurred
  - Fixed infinitive loop bug when voice subtitle contains too long word (`sithVoice_AddSubtitle`)
  - Fixed accessing null pointer in `sithWhip_Reset` when `sithCamera` is already closed.  
    Fixed checking for null `sithWeapon_SendMessageAim` before calling  
    function`sithWeapon_IsLocalPlayerUnableToUseWeapon` in `sithWeapon_SendMessageAim` functions.  
    This 2 fixes solve the game crash when player is aiming with whip and exits the game/program
    at the same time.

  - Fixed game crash when player aims with the whip and exits the game simultaneously by:
    - Addressing a null pointer access in `sithWhip_Reset` when `sithCamera` is already closed.
    - Adding a null check for `sithWeapon_SendMessageAim` before calling `sithWeapon_IsLocalPlayerUnableToUseWeapon`.
    - Added high poly checkbox option to developer dialog (`High poly objects`)
    - Added high poly checkbox option to gameplay options (`High poly objects`)

### Game play:
- Fixed the direction of fired projectiles for 2-hand-held weapons by setting the initial direction.  
  This should resolve the issue of random crashes when firing the weapon, as the projectile will now be correctly aimed at the target.
- Fixed damaging player when game runs at > 40 FPS and Taklit's part, Azerim's part or tool from beyond runs out of energy (`sithPlayer_Update`)
- Fixed rendering file list in load game dialog
- Fixed DPI scaling of dialogs
- Fixed bug where controls could become unresponsive when climbing down a whip and pressing the jump-off key simultaneously.
- Enabled HD 3D models by default

### Display & Render:
  - Added "simulated" VSync in window mode
  - Added resolution cap to HD resolutions since Direct3D3 doesn't support higher resolutions
  - Fixed raster to use correct vertices buffer when in vertex only mode
  - Fixed clearing raster vertex buffer on startup
  - Added option to disable VSync in `stdDisplay_Update`
  - Fixed rendering of sprite when fog is globally disabled
  - Fixed rendering of polyline when fog is globally disabled
  - Fixed projecting Z coordinate when camera aspect ratio != 1.0  
    In addition, this resolves rendering of ceiling sky when aspect ratio != 1.0
  - Fixed screen space projection by correctly applying camera aspect ratio
  - Fixed restoring backbuffer when surface is lost on surface lock
  - Removed hardcoded 16 BPP resolution limitation; the game now defaults to the resolution stored in settings.
  - Removed hardcoded 16 BPP startup resolution limitation when initializing developer dialog allowing for the resolution stored in settings to be selected by default.
  - Set 32 BPP resolution as default
  - Fixed using 32 BPP resolution stored in settings

### HUD:
  - (`JonesDialog`) Fixed rendering game background when system dialog box is open
  - Removed help menu option
  - Fixed inventory menu position for wide screen resolutions
  - Fixed inventory menu scaling when aspect ratio is other than 4:3
  - Fixed inventory changed animation position and scaling when aspect ratio is other than 4:3
  - Fixed scaling of HUD health & endurance indicators for screen resolutions other than 4:3
  - Fixed possible menu close lock and game freeze due to uninitialized icon translation move rate.
  - Fixed start icon transition when closing menu.  
    Properly initialized move rate for the first transitioning icon, preventing its immediate disappearance.
  - Fixed bug in inventory item change render function (`JonesHud_RenderInventoryItemChange`) which used  
    an unbounded yaw value (yaw > 360°) in the calculation of the item's yaw angle. This could lead to  
    an infinite loop and prevent the menu from opening.
  - Fixed rotation bug for selected inventory item (`JonesHud_UpdateItem`).  
    The yaw added to delta yaw was not bounded to 360 degrees, which could lead to incorrect rotation of the item.
  - Fixed rendering end credits on different screen resolutions
  - Fixed fadeout of credits theme music
  - Increased credits fadeout to 2 sec
