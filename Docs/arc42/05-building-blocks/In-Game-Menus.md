# In-game menus

Status: built in the Babylon column on 2026-11-07 ([ADR-0026](../09-decisions/ADR-0026-in-game-menus.md)),
including the Controls screen. The Null column keeps all of its default-returning stubs.
Since 2026-11-15 the menus draw at the window's native resolution through the present overlay, independent
of the game's render resolution ([ADR-0035](../09-decisions/ADR-0035-native-resolution-menus.md)).

Built in M7.6 ([ADR-0028](../09-decisions/ADR-0028-modern-menu-style-and-always-on-gamepad.md)): a modern
style with a new main menu, one tabbed Options screen in place of the separate settings screens and the old
Settings hub, the Cinzel and Jost menu fonts and button prompts. The gamepad is always on: a connected pad
works alongside the keyboard and mouse, and the Controls tab has no controller toggle. The Display tab drops
the Performance row; the performance level is gone and the game always runs at the retail default 4
([ADR-0048](../09-decisions/ADR-0048-no-performance-level.md)).

## Layers

| Part | Where | Responsibility |
|---|---|---|
| `ui` module | `Babylon/ui/` | Widgets, layout, screen stack, focus, keyboard/mouse/gamepad navigation, cvar binding, the `Painter` interface. Game-agnostic, with a Null painter |
| Painter and assets | [`RenderPainter`](../../../Babylon/uirender/include/babylon/uirender/RenderPainter.h), [`JonesUiAssets.cpp`](../../../Jones3D/Platform/Babylon/JonesUiAssets.cpp), [`JonesUiSkin.cpp`](../../../Jones3D/Platform/Babylon/JonesUiSkin.cpp) | Draws the ui through the Babylon render device at the target's pixel scale (ADR-0035); `JonesUiAssets` loads the packaged Cinzel/Jost fonts, prompt PNGs and RGB thumbnails. The skin keeps the HUD's menu colors |
| Context and modal loop | [`JonesUiContext.cpp`](../../../Jones3D/Platform/Babylon/JonesUiContext.cpp), [`JonesUiModal.cpp`](../../../Jones3D/Platform/Babylon/JonesUiModal.cpp) | The column's one `RenderPainter`, font set and `babylon::ui::Ui`, reference counted for nested screens; the blocking frame loop that pumps platform events, presents the game frame (or a game-renderer background) and handles resizes and window closes. The context installs the present overlay that draws the background, dim and screen at native resolution, and holds the session background so nested or later screens reuse it |
| Screens | `Jones3D/Platform/Babylon/JonesUi*.cpp` (table below) | The Jones3D screens as declarative structs, with the Indy font and skin |
| Wrappers | the same files | The recovered `jonesConfig_*` functions: each runs the modal loop around its screen and returns the original result |

## Screens

| Screen | Opened from | Source | Notes |
|---|---|---|---|
| Main menu | Startup, unless `startMode` says otherwise | [`JonesUiMainMenu.cpp`](../../../Jones3D/Platform/Babylon/JonesUiMainMenu.cpp) | Continue, New Game, Load Game, Options, Exit Game; background is the finished load-screen map of a level, with its title. `startMode` 5; a missing value or 2 opens it in the windowed build, and 1, 3 and 4 defer their screens until display and sound are up |
| Pause menu | Escape or gamepad Start in game | [`JonesUiPauseMenu.cpp`](../../../Jones3D/Platform/Babylon/JonesUiPauseMenu.cpp) | Resume, Quick Save, Save, Load, Options, Statistics, Exit. Quick Save saves to the F5 slot and is greyed out while saving is disabled or a save or restore is pending |
| Options | Main menu and pause menu | [`JonesUiOptions.cpp`](../../../Jones3D/Platform/Babylon/JonesUiOptions.cpp) | One tabbed screen: Gameplay, Controls, Display and Sound. Tabs switch with Q/E, LB/RB or a click; each row is a setting and a help column describes the focused one. The tabs reuse the standalone builders below. **Apply** (or Back/Esc/the pad's B) applies every tab's changes |
| Save, Load | Pause menu, main menu, and HUD menu when `engine.ui.hud.systemIcons` is true | [`JonesUiSaveLoad.cpp`](../../../Jones3D/Platform/Babylon/JonesUiSaveLoad.cpp) | Save folder list with thumbnail, level display name and date; the thumbnail row is hidden when a save has none; the default save name uses the level display name; overwrite and load warnings |
| Exit | Pause menu, and HUD menu when `engine.ui.hud.systemIcons` is true | [`JonesUiSaveLoad.cpp`](../../../Jones3D/Platform/Babylon/JonesUiSaveLoad.cpp) | Offers to save first |
| Gameplay tab | Options | [`JonesUiGameplaySettings.cpp`](../../../Jones3D/Platform/Babylon/JonesUiGameplaySettings.cpp) | Original options, the read-only profile and the enhancements that are runtime keys, including **Interaction prompts** (`ui.hud.interactionPrompts`: Use/Pick up hints, on in Enhanced and locked off in Retail), **D-pad display** (`ui.hud.dpadDisplay`: Off, Fade or Always, default Fade in Enhanced and locked off in Retail), **Weapon wheel** (`gameplay.weaponWheel`: on in Enhanced and locked off in Retail) and **Weapon wheel slow motion** (`gameplay.weaponWheelSlowMotion`: same) |
| Controls tab | Options | [`JonesUiControls.cpp`](../../../Jones3D/Platform/Babylon/JonesUiControls.cpp) | Scheme picker, New, Delete, **Controller** and **Keyboard & Mouse** rows, the **Mouse camera** toggle, the **Keyboard & mouse style** and **Gamepad style** choices (`engine.input.keyboardControlStyle`, `engine.input.gamepadControlStyle`: Modern or Classic), the **Invert mouse Y axis** and **Invert mouse X axis** toggles (`engine.input.invertMouseY`, `engine.input.invertMouseX`) under the keyboard & mouse style, the **Invert Y axis** and **Invert X axis** toggles (`engine.input.invertCameraY`, `engine.input.invertCameraX`) under the gamepad style, Rumble and **Reset to defaults**. The **Scheme** row lists **Modern keyboard and gamepad**, **Classic keyboard and gamepad**, an original 1999 preset (0 to 2) only when it was the selected scheme when the screen opened, and then the custom schemes in list order; the Classic scheme's stored name and `controls.configFile` value remain `Keyboard and gamepad`. The reset is enabled for every scheme, asks first, restores a built-in scheme from the shipped defaults and deletes the user's saved copy of a built-in scheme on Apply instead of writing a new one, so later default changes reach the player; a custom scheme resets to the style default as before. Picking the built-in **Modern keyboard and gamepad** scheme moves the **Keyboard & mouse style** row to Modern at once, and resetting that scheme sets both style rows to Modern; both are stored only on Apply, and opening the tab or choosing another scheme leaves the style rows alone. The menu's W/S/A/D navigation follows the style row at once, before Apply. Writes `controls.configFile`, `controls.mouse`, a style or invert key when its row changed and `engine.input.rumble`, and applies the active scheme. The style rows are locked in the Retail profile and non-QOL builds; the invert rows are QOL-only and unlocked in Retail. The gamepad is always on, so there is no controller toggle. A new Enhanced install starts with the mouse camera on and Modern keyboard and mouse |
| Button Layout | Controls tab, Controller or Keyboard & Mouse | [`JonesUiButtonLayout.cpp`](../../../Jones3D/Platform/Babylon/JonesUiButtonLayout.cpp) | One framed row per action with its input icon, a scrolling list, a pad diagram with action callouts, Bind, a visible **Reset to defaults** row and Back. The reset restores only that device's bindings after a Yes/No question; the prompt bar shows the pad's Y/North button or the keyboard's R, and both also work as shortcuts. Back keeps the changes and writes/rebinds the scheme; it skips validation and writes when nothing changed. A built-in scheme becomes a custom copy only on a real change; when it matches its built-in data it keeps no user copy, so a stale saved copy is removed and later default changes reach the player. Gamepad stick-owned movement/camera rows show a lock only in the Modern gamepad style (the keyboard screen keeps its rows because Modern keyboard still reads the keys), and the required-action check keeps the original weapon, optional artifact-hot-key and stick-owned exemptions (ADR-0036) |
| Display tab | Options | [`JonesUiDisplaySettings.cpp`](../../../Jones3D/Platform/Babylon/JonesUiDisplaySettings.cpp) | Resolution, window mode, renderer options (Advanced Display merged in), and the **Brightness...** entry that opens the calibration. No Performance row; the game always runs at level 4 |
| Brightness calibration | First windowed start when `engine.renderer.brightness` is missing from `Jones.cfg`, and Options > Display > Brightness... | [`JonesUiBrightnessCalibration.cpp`](../../../Jones3D/Platform/Babylon/JonesUiBrightnessCalibration.cpp) | A dark test pattern of three symbols on black at scene values 0.03, 0.06 and 0.12, drawn with the final tone-map pass's exposure, operator and brightness formula, a 0.6..1.8 slider in 0.05 steps, **Default** (1.0), and OK. OK and Back both keep the value and write the key, like the other Options changes; the slider also previews the open frame owner at once. The first-start screen runs after the setup wizard and game window and before the main menu; the headless and Null columns never show it |
| Sound tab | Options | [`JonesUiSoundSettings.cpp`](../../../Jones3D/Platform/Babylon/JonesUiSoundSettings.cpp) | Master volume, reverse stereo, output device |
| Statistics | Pause menu, and HUD menu when `engine.ui.hud.systemIcons` is true | [`JonesUiEndScreens.cpp`](../../../Jones3D/Platform/Babylon/JonesUiEndScreens.cpp) | |
| Level completed, Store | End of level | [`JonesUiEndScreens.cpp`](../../../Jones3D/Platform/Babylon/JonesUiEndScreens.cpp), [`JonesUiStore.cpp`](../../../Jones3D/Platform/Babylon/JonesUiStore.cpp) | Store is a list with quantities |
| Game over | Death | [`JonesUiEndScreens.cpp`](../../../Jones3D/Platform/Babylon/JonesUiEndScreens.cpp) | Restart, Load, Quit |
| Message | Errors and notices | [`JonesUiModalMessage.cpp`](../../../Jones3D/Platform/Babylon/JonesUiModalMessage.cpp) | Native message box only when rendering failed at startup |

Dropped: Insert CD (all data is installed; a missing file gets a message screen naming it).

## Default keyboard and gamepad scheme

New installs use the `JONES_STR_DFLTPAD` ("Keyboard and gamepad") default scheme when
`controls.configFile` names no active scheme; a remembered active scheme stays as it is. When either
per-device style is Modern, new installs use the `JONES_STR_DFLTMODERN` ("Modern keyboard and
gamepad") scheme instead ([Control-And-Input.md](Control-And-Input.md#modern-control-style-end-to-end)).
The Keyboard and gamepad scheme keeps the first default's keyboard bindings and adds this pad
layout inside the classic movement model. Start stays unbound because the pause menu reads it
directly. The Controls menu labels this scheme **Classic keyboard and gamepad**; its stored name and
`controls.configFile` value stay `Keyboard and gamepad`. See
[Control-And-Input.md](Control-And-Input.md#control-scheme-files) for the scheme format.

The built-in data is authoritative for a built-in scheme. A user `.kfg` saved under a built-in name
is a stale copy: **Reset to defaults** removes it on Apply, and an unchanged built-in scheme writes
no user copy of its own, so a later change to the shipped defaults reaches the player.

| Pad | Action |
|---|---|
| Left stick | Walk forward/back, turn left/right |
| A (South) | Jump |
| X (West) | Activate (grab, pull, push, open; fires with a weapon drawn) |
| RT | Activate as well (fire) |
| B (East) | Roll |
| Y (North) | Toggle weapon |
| LB / RB | Step left / step right |
| LT (hold) | Run |
| L3 | Crawl |
| R3 | Look |
| D-pad up / down | Toggle light / Health |
| D-pad left / right | Previous / next weapon (or the two weapon wheel slots while the wheel's pad part is active) |
| Back (View) | Interface (inventory) |

## Rules

- The simulation is paused while any screen is open; the last frame stays behind it, dimmed by the present
  overlay.
- Menus draw after the game frame is presented to the window, at the window's native pixel size, independent
  of the game render resolution ([ADR-0035](../09-decisions/ADR-0035-native-resolution-menus.md)).
- The Options screen keeps each tab's changes when the player leaves it: Apply and Back/Esc/the pad's B
  both save and close, as in a modern game (ADR-0028). The Button Layout screens' Back also keeps their
  edits and applies them. The Options background is the menu image or game frame,
  darkened by the overlay; it has no panel box.
- Every screen opened while a `JonesUiContext` is held reuses that session's background and dims it once; a
  screen never captures the screen before it, nested or sequential.
- A game-renderer background (the main menu wallpaper) is drawn before the present; the overlay draws the
  dim, the shade and the screen. A closed screen cannot stay visible because the screen is never drawn into
  the game back buffer.
- The Save and Load rows show the save name, the level display name and the date; a level is matched
  to the level table by its header file name, and a save without a thumbnail reserves no image row.
- The wrappers keep each original function's return values and call order.
- Text comes from the `JONES_STR_*` strings; layout uses a virtual canvas 480 units high, as wide as the
  window's aspect. Labels the original never had are English in code and go through `JonesUiText_Get`,
  which answers German when the menu language is German ([ADR-0045](../09-decisions/ADR-0045-menu-language.md)).
- Text encoding: the game's string table is Latin-1, the menus draw UTF-8. Table text is converted once where
  the menus take it (`JonesUiContext_ResolveString`, `JonesUiContext_Latin1ToUtf8`); a new screen that reads
  `jonesString_GetString` directly must convert too, or umlauts show as `?`.
- The HUD item menu keeps working with keyboard and gamepad through the normal game actions. Escape opens
  the pause menu; the HUD menu opens on the active control scheme's interface key, with Tab and gamepad Back
  as a fallback when the scheme binds none. The Controls screen makes those binds editable
  ([Control-And-Input.md](Control-And-Input.md#menu-and-pause-keys)).
- Menus are silent like the original dialogs; the Jones skins report no sound cues.

## Mouse and navigation keys

- The mouse works in every screen, in both profiles: moving the pointer really onto a focusable row moves
  the focus there; a still mouse does not take focus from the keyboard or gamepad. Hovering changes no list
  selection, no text and no scroll position. A click on a row focuses it; a click on the focused button
  accepts it once; a click on a slider's minus/plus or a choice's arrow changes the value and holding it
  repeats like a held stick. The setup window follows the mouse the same way.
- The arrow keys, Tab/Shift+Tab, Enter/Escape, Q/E for tabs and the gamepad work as before. With the Modern
  keyboard style, W/S/A/D are a second set of direction keys beside the arrows: W/S up/down and A/D
  left/right, including key repeat. Classic and the Retail profile (always Classic) get no WASD keys.
  The map is installed with the menu context and changes at once in Options when the keyboard style or
  the control scheme (the built-in Modern scheme moves the style to Modern) changes, before Options is left.
- While a text field (the save name, a new scheme name) has focus, W/A/S/D type letters and do not navigate.
  A binding capture still captures W/A/S/D as keys; the Button Layout screen keeps its own key handling and
  captures them the same way.
- Store item quantities use whole-number sliders, so they show as `3`, not `3.00`. The maximum, prices,
  refusal messages and purchase question are unchanged; clicking plus on an item that costs more than the
  balance does nothing, like pressing right on it today. A message box opened by a click stops the held plus
  button from repeating.
- A click acceptance reports one action: a click that opens a question (overwrite, load warning, exit save,
  reset or purchase) consumes it once and the question's own button handles its answer.
