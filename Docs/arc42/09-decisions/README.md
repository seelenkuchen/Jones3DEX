# 9. Architecture decisions

Each decision is an ADR in the [Nygard format](https://cognitect.com/blog/2011/11/15/documenting-architecture-decisions):
context, decision, consequences. Decisions aren't edited after the fact; a new ADR supersedes an old one.

| ADR | Decision | Status |
|---|---|---|
| [ADR-0001](ADR-0001-hard-fork.md) | Hard fork from OpenJones3D | Accepted |
| [ADR-0002](ADR-0002-source-port-on-babylon-engine.md) | A Kex-style source port on the Babylon Engine | Accepted |
| [ADR-0003](ADR-0003-fidelity-split.md) | Original simulation, enhanced presentation | Accepted |
| [ADR-0004](ADR-0004-drop-binary-compatibility.md) | Drop binary compatibility with the retail executable | Accepted |
| [ADR-0005](ADR-0005-game-logic-stays-c11.md) | Game logic stays C11 with recovered names | Accepted |
| [ADR-0006](ADR-0006-babylon-engine-in-repo.md) | Babylon Engine lives in this repository, game-agnostic | Accepted |
| [ADR-0007](ADR-0007-adapter-between-game-and-babylon.md) | An adapter between the game and Babylon | Accepted |
| [ADR-0008](ADR-0008-babylon-license.md) | Babylon Engine is MPL-2.0 with permissive dependencies | Accepted |
| [ADR-0009](ADR-0009-sdl3-and-sdl3-gpu.md) | SDL3 for the platform and the SDL3 GPU API for rendering | Accepted |
| [ADR-0010](ADR-0010-miniaudio.md) | miniaudio for audio | Accepted |
| [ADR-0011](ADR-0011-retire-win32-directx.md) | Retire the Win32 and DirectX path after renderer parity (amended: once the references are recorded) | Accepted |
| [ADR-0012](ADR-0012-desktop-first-portable-interfaces.md) | Desktop platforms first, portable interfaces | Accepted |
| [ADR-0013](ADR-0013-cvars-in-foundation.md) | Cvars are part of the Babylon foundation | Accepted |
| [ADR-0014](ADR-0014-arc42-documentation.md) | Architecture documentation in arc42 | Accepted |
| [ADR-0015](ADR-0015-babylon-modules-as-cmake-targets.md) | Babylon modules as CMake targets | Accepted |
| [ADR-0016](ADR-0016-virtual-interfaces-chosen-at-startup.md) | Babylon interfaces are virtual, backends are chosen at startup | Accepted |
| [ADR-0017](ADR-0017-babylon-toolchain-and-dependencies.md) | Babylon builds as C++20 with pinned dependencies and doctest | Accepted |
| [ADR-0018](ADR-0018-replays-record-frame-time-and-raw-input.md) | Replays record frame time and raw input per frame | Accepted |
| [ADR-0019](ADR-0019-user-directory-for-writes.md) | Writes go to a user directory; the game keeps its search order | Accepted |
| [ADR-0020](ADR-0020-cvar-flags.md) | Cvars carry flags, including a simulation flag | Accepted |
| [ADR-0021](ADR-0021-detect-game-data.md) | Detect the installed game data at startup | Accepted |
| [ADR-0022](ADR-0022-shaders-compiled-at-build-time.md) | Shaders are compiled at build time, with a local cache | Accepted |
| [ADR-0023](ADR-0023-advanced-graphics-on-the-cpu-geometry-path.md) | Advanced graphics start on the CPU geometry path | Accepted |
| [ADR-0024](ADR-0024-render-capture-by-renamed-backends.md) | The render capture interposes on renamed backends | Accepted |
| [ADR-0025](ADR-0025-babylon-render-interface.md) | Babylon render interface | Accepted |
| [ADR-0026](ADR-0026-in-game-menus.md) | In-game menus replace the Win32 dialogs | Accepted |
| [ADR-0027](ADR-0027-sound-completion-on-game-time.md) | Sound completion follows game time, not the audio device | Accepted |
| [ADR-0028](ADR-0028-modern-menu-style-and-always-on-gamepad.md) | Modern menu style, button prompts and an always-on gamepad | Accepted |
| [ADR-0029](ADR-0029-modern-controls.md) | Modern controls as an Enhanced option | Accepted |
| [ADR-0030](ADR-0030-fixed-50hz-physics.md) | Physics always integrates at the original 50 Hz step | Accepted |
| [ADR-0031](ADR-0031-babylon-font-and-image-modules.md) | Babylon font and image modules for the menu assets | Accepted |
| [ADR-0032](ADR-0032-packages-and-game-data-location.md) | Packages and game data location | Accepted |
| [ADR-0033](ADR-0033-babylon-ui-render-painter.md) | A Babylon UI render painter | Accepted |
| [ADR-0034](ADR-0034-setup-wizard.md) | A setup wizard for the game data | Accepted |
| [ADR-0035](ADR-0035-native-resolution-menus.md) | Menus render at the window's native resolution | Accepted |
| [ADR-0036](ADR-0036-button-layout-binding-screens.md) | Controller and Keyboard & Mouse Button Layout screens | Accepted |
| [ADR-0037](ADR-0037-side-effect-free-presentation-queries.md) | Presentation queries are side-effect free | Accepted |
| [ADR-0038](ADR-0038-quick-whip.md) | Quick whip reuses the Modern step-left row | Accepted |
| [ADR-0039](ADR-0039-fixed-tick-interpolated-rendering.md) | Fixed simulation tick with interpolated rendering | Accepted |
| [ADR-0040](ADR-0040-per-pixel-dynamic-lighting.md) | Per-pixel dynamic lighting | Accepted |
| [ADR-0041](ADR-0041-shadows.md) | Shadows | Proposed |
| [ADR-0042](ADR-0042-babylon-second-game.md) | Babylon serves a second game | Accepted |
| [ADR-0043](ADR-0043-babylon-postfx-module.md) | The Babylon post-processing module | Accepted |
| [ADR-0044](ADR-0044-windows-installer.md) | The Windows installer and bundled innoextract | Superseded by [ADR-0054](ADR-0054-msi-installer.md) |
| [ADR-0045](ADR-0045-menu-language.md) | The menu language follows the game data | Accepted |
| [ADR-0046](ADR-0046-hdr-once-per-frame-ldr-per-output.md) | HDR effects run once per frame, LDR effects once per output | Accepted |
| [ADR-0047](ADR-0047-per-particle-effects-and-firelight.md) | Particles and firelight are restyled while drawing | Accepted |
| [ADR-0048](ADR-0048-no-performance-level.md) | No performance level: the game always runs at level 4 | Accepted |
| [ADR-0049](ADR-0049-starry-sky.md) | Stars are drawn on the night sky faces | Accepted |
| [ADR-0050](ADR-0050-extra-data-at-the-end-of-a-save-game.md) | Extra data at the end of a save game | Accepted |
| [ADR-0051](ADR-0051-weapon-wheel.md) | The weapon wheel sends the same key presses as the number keys | Accepted |
| [ADR-0052](ADR-0052-healing-item-choice.md) | The healing item choice is picked on a healing page of the weapon wheel and kept in the save game | Accepted |
| [ADR-0053](ADR-0053-new-inventory-row.md) | The new inventory is one fast row beside the original menu | Accepted |
| [ADR-0054](ADR-0054-msi-installer.md) | The Windows MSI installer | Accepted |
| [ADR-0055](ADR-0055-moves-that-start-by-themselves.md) | Moves that start by themselves repeat the key press's own checks | Accepted |
| [ADR-0056](ADR-0056-faster-and-turned-animations.md) | A faster or turned animation takes everything timed with it along | Accepted |
