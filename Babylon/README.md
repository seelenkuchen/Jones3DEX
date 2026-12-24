# Babylon Engine

Babylon is a game-agnostic platform framework. It is C++20, licensed under the Mozilla
Public License 2.0 ([LICENSE](LICENSE)), and builds both alone and as a subdirectory of a
parent project.

## The boundary

No code in `Babylon/` includes anything from outside `Babylon/` or names a game. Only the tests of
`font`, `image` and `uirender` read files from outside: a font and an image in `../Data/ui/`.
All dependencies are permissive: zlib, MIT, BSD, Apache-2.0 or public domain, plus NCSA for one
build tool. They are recorded in [third_party/README.md](third_party/README.md).

Decisions are in [../Docs/arc42/09-decisions/](../Docs/arc42/09-decisions/README.md): ADR-0006,
ADR-0008 and ADR-0015 to ADR-0017 for the framework, and the ones named below.

## Layout

Each module has one job and is one CMake static-library target (ADR-0015):

    <module>/
        include/babylon/<module>/   public headers, the only thing other modules see
        src/                        private implementation, the Null backend included
        backends/<backend>/         code of the SDL3 or miniaudio backend, with its own tests/
        shaders/                    HLSL shaders, compiled at build time
        tests/                      doctest unit tests

A module has only the directories it needs. An interface that hides a device or the operating
system has a real backend and a Null backend. The Null backend keeps the same contract without
the device, for tests and headless runs.

| Interface | Real backend | Null backend |
|---|---|---|
| `time::Clock` | SDL3 (`createSdlClock`) | `NullClock` |
| `files::FileSystem` | SDL3 (`createSdlFileSystem`) | `NullFileSystem` |
| `platform::Platform` | SDL3 (`createSdlPlatform`) | `NullPlatform` |
| `process::Process` | SDL3 (`createSdlProcess`) | `NullProcess` |
| `audio::Device` | miniaudio (`createMiniaudioDevice`) | `NullDevice` |
| `render::Device` | SDL3 GPU (`createSdlGpuDevice`) | `NullDevice` |

## Modules

### Foundation

`core` holds the version, assertions and a number parser that ignores the locale. `log` is the
global logging API with pluggable sinks.

`time` has a monotonic clock and `FrameLimiter`, which paces a presentation loop. The limiter
reads only the clock it is given, never game time, and its deadlines don't drift. With the Null
clock a test can check a frame cap without real sleeps.

`cvars` holds named, typed settings with defaults, ranges, flags and change callbacks (ADR-0013,
ADR-0020). A `Registry` is an ordinary object owned by the composition root, never a global.

### Operating system

`files` hides the host file system: file access, directory listing, the base path and a per-user
writable path (ADR-0019). Its Null backend keeps the whole tree in memory.

`platform` hides the operating system layer (ADR-0009): windows, message boxes, native file and
folder pickers, gamepad rumble and one polled queue of events.

`process` runs an external program without a shell, delivers its combined output as lines and
stops it on request. Its Null backend replays scripted output.

`input` has no backend of its own. `InputState` folds the polled events into the state a caller
reads per frame. `InputScript` replays recorded events, so a headless run sees exactly the events
a device would send (ADR-0018).

### Assets

`font` loads a TrueType file from bytes and bakes the glyphs a caller asks for into an 8-bit
coverage atlas with metrics. It also reports kerning. `image` decodes PNG bytes into RGBA8. Both
run on the CPU only and read no files themselves (ADR-0031).

### Sound

`audio` hides the sound output (ADR-0010). A `Device` lists and opens output devices and owns
immutable sounds and voices behind typed handles. It applies gain, pan, pitch, 3D position,
distance attenuation, doppler and a listener. Streams play PCM blocks the caller pushes. Device
loss is a polled event. Sounds, voices and their settings survive closing, reopening and
switching outputs.

The Null backend keeps the whole state and advances playback only through a test helper. The
miniaudio backend mixes the voices itself on a low-level `ma_device`.

The contract tests run on both backends. For them the miniaudio backend runs on miniaudio's own
null output (`MiniaudioOptions::useNullBackend`), so they need no sound card. That output has no
clock a test can control, so the checks that step a voice forward run only on the Null backend.
`backends/miniaudio/tests/` covers playing to the end and stream underrun on the host clock
instead.

### Rendering

`render` hides the GPU (ADR-0025). A `Device` owns textures, buffers, samplers and pipelines
behind typed handles. A frame is recorded into a `CommandList` (passes, bindings, draws, texture
copies, buffer updates) and submitted once. `Device::submit` checks every command against the
live resources, the same way for every backend. A device also reports its present modes (V-Sync,
and immediate and mailbox where the driver and window support them), and the caller chooses one.

The Null backend keeps contents in memory, so uploads, clears of color targets, copies and
readback are real. It does not rasterize. By default it records what it executed, for tests.

The SDL GPU backend runs on Vulkan, Direct3D 12 or Metal. It is headless or draws to a window of
the SDL platform, whose `SDL_Window` it gets through `platform::sdlWindowOf`. The contract tests
run against it too, on Mesa's lavapipe where there is no GPU. Without a driver they report it as
skipped, or fail when `BABYLON_REQUIRE_GPU=1` is set.

The next three modules have no backend of their own: they draw through a `render::Device`. They
contain compiled shaders, so they are built only when `BABYLON_BUILD_SHADERS` is on.

`uirender` draws a `ui` screen straight onto a `render::Device` (ADR-0033), for a caller that has
no renderer of its own, such as a setup wizard. `RenderPainter` batches fills, images and baked
font glyphs with one textured, vertex-colored pipeline and turns the clip stack into scissor
rectangles. It draws to the swapchain or to an offscreen color target. It submits a frame of its
own or records into a command list the caller owns.

`shadow` renders shadow maps from triangle lists (ADR-0041):

- `DirectionalShadowMap` renders one depth map for a directional light. It fits an orthographic
  light view around the casters, with a margin and an origin snapped to whole texels. The fit is
  relative to the camera's view, or fixed in the world after `setViewToWorld()`. A fit-only batch
  shapes the fit but is not drawn. Receivers map a view-space position with
  `viewToShadowTexture()`.
- `PointShadowMaps` renders up to four point lights. Each light gets six cube faces, all as
  layers of one 2D array depth texture. Every light draws the shared casters and its own extra
  casters, and can ignore casters very close to it. `uniforms()` returns what a receiving shader
  needs.
- `StaticCasterSet` keeps casters that don't move in their own vertex buffer. They are uploaded
  once and can be drawn into both kinds of map. Casters that move are streamed every frame.
- `StaticCasterGrid` finds the static triangles near a point on the CPU, so a point light draws
  only the geometry within its reach.
- `ShadowMath.h` has the matrices and light fits the maps use.

Both kinds of map come with a linear comparison sampler for the receivers.

`postfx` runs full-screen effects over a rendered scene (ADR-0043). An `Effect` records its
passes from one input texture into one output texture. It gets the frame's color, optional depth
and normals, size, projection and game time. The effects are:

| Effect | Stage | What it does |
|---|---|---|
| `ContactShadowEffect` | HDR | Darkens pixels whose short path to a directional light is blocked in the depth buffer; can smooth the result over time |
| `ShadowReceiveEffect` | HDR | Darkens pixels that a directional shadow map says are blocked; takes the map as plain inputs, so `postfx` does not depend on `shadow` |
| `CopyEffect` | Resolve | Copies and scales the image, and clamps HDR values to 0..1 |
| `VignetteEffect` | LDR | Darkens the image toward the corners |
| `FilmGrainEffect` | LDR | Adds noise that changes with the frame index |

`Chain` runs the HDR effects, then one resolve effect, then the LDR effects, over scratch targets
from a `TargetPool`. The resolve is `CopyEffect` unless the caller adds another; the module has no
tone map of its own. `Resources` holds the shared clamping samplers and the full-screen vertex
shader. Effects own their pipelines and can also be recorded alone, without the chain.

A frame is recorded in two parts (ADR-0046). `recordScene()` runs the HDR effects once and keeps
their result. `recordOutput()` runs the resolve and the LDR effects from it into an output, also
again later and at another size, for a screenshot or a recording. `record()` does both for one
output.

### Menus

`ui` is the menu toolkit (ADR-0026). It has a screen stack and declarative widgets: labels,
images, buttons, toggles, sliders, choices, lists, binding capture and text entry. Layout is
automatic on a canvas 480 units high and 480 * aspect units wide. Focus works with keyboard, mouse
and gamepad. Widgets can be bound to cvars, and results arrive in one polled event queue.

It draws through the `Painter` interface, so it never depends on `render`. `NullPainter` records
the draw calls for tests, and `uirender` has a painter for a `render::Device`.

## Declaring a module

    babylon_add_module(<name>
        SOURCES <files...>
        [DEPS <babylon modules...>]          # private dependencies
        [PUBLIC_DEPS <babylon modules...>]   # dependencies in public headers
        [LIBS <external targets...>])        # non-Babylon targets, linked PRIVATE

Creates the library `babylon_<name>` (alias `babylon::<name>`) with C++20, Babylon's
warning flags and, with `BABYLON_SANITIZE=ON`, address and undefined behavior sanitizer
flags (GCC and Clang only; MSVC refuses the option). Dependencies must name modules added
before this one, so the target graph stays acyclic. `LIBS` names targets outside Babylon, such
as `${BABYLON_SDL3_TARGET}` from `cmake/BabylonSdl3.cmake`; an unknown target is a configure
error.

    babylon_add_module_tests(<name>
        SOURCES <files...>
        [DEPS <babylon modules...>])        # modules the tests use directly

Links `babylon_<name>` against the shared doctest main and registers the test
`babylon.<name>` with the labels `babylon;unit`. An optional `DEPS` module is
checked like a module dependency and linked PRIVATE to the test executable,
for modules the tests call that the tested module keeps private, such as
`log` when a test attaches a `CaptureSink`; such a link adds no edge to the
module graph.

## Shaders

    babylon_add_shaders(<target>
        SOURCES <name>.vert.hlsl | <name>.frag.hlsl ...
        [NAMESPACE <c++ namespace>]          # default babylon::shaders
        [PUBLIC_HEADER])

It compiles HLSL at build time through SDL_shadercross into
SPIR-V, DXIL and MSL ([ADR-0022](../Docs/arc42/09-decisions/ADR-0022-shaders-compiled-at-build-time.md)).
Each file holds one stage and is named `<name>.vert.hlsl` or `<name>.frag.hlsl`; its entry point is
`main`. The generated header, `#include <babylon/shaders/<target>.h>`, declares one function per file
(named in camel case, so `my_tint.frag.hlsl` becomes `myTintFrag()`) that returns a
`const babylon::render::ShaderDesc&`. Textures and samplers use the register spaces SDL GPU expects:
vertex textures in space0 and vertex uniform blocks in space1, fragment textures in space2 and fragment
uniform blocks in space3, slots from 0. Read-only storage buffers follow the textures of their stage.
Storage textures are not supported. Shaders must not `#include` other files: the cache key covers only
the file itself, the toolchain and the options.

It can be called from any directory of a project that added Babylon; `<target>` must link
`babylon_render`. The generated header directory is PRIVATE to `<target>`; `PUBLIC_HEADER` makes it
PUBLIC, for a library of shaders that other targets link and include.

`BABYLON_BUILD_SHADERS` (default ON) builds the toolchain and the shaders. OFF skips both and the modules
`uirender`, `shadow` and `postfx`, and `babylon_add_shaders()` becomes a configure error.
`BABYLON_CACHE_DIR` (default `.cache/` under the top-level source directory) holds the toolchain under
`shadercross/` and the compiled shaders under `shaders/`. `BABYLON_SHADERCROSS` names an existing executable to use instead of building one, and
`BABYLON_DXC_ROOT` a DXC install in the layout of its release packages, for hosts without a prebuilt one
(there is one for Linux and Windows on x86_64).

## Build and test alone

    cmake -S Babylon -B build/babylon -G Ninja
    cmake --build build/babylon
    ctest --test-dir build/babylon --output-on-failure

The first configure downloads SDL3, unless a recent enough one is installed, and builds the
shader toolchain, unless it is in the cache.

A parent project calls `add_subdirectory(Babylon)` and `enable_testing()`. `BABYLON_BUILD_TESTS`
(default ON) builds the tests and `BABYLON_SANITIZE` (default OFF) adds the sanitizer flags.

## Checks

`tools/check_boundary.py` enforces the boundary. Every `#include` must resolve to a Babylon
header, a C++20 standard header, a generated shader header or a third-party header at an allowed
location. Public headers may include only Babylon and standard headers. No game name may appear
in code or CMake files. It also checks that `third_party/README.md` lists every vendored
directory and FetchContent dependency, and that every license listed there is permissive
(ADR-0008).

`tools/check_graph.py` compares the module graph of the standalone build with `allowed-deps.txt`.
Each module's direct dependencies must match exactly and the graph must be acyclic. It reads the
output of a configure with `--graphviz`:

    cmake -S Babylon -B build/babylon -G Ninja --graphviz=build/babylon/graph.dot
    python3 Babylon/tools/check_graph.py build/babylon/graph.dot Babylon/allowed-deps.txt

The boundary check and a self-test of both checks run as ctest tests labelled `check`, if Python 3
is found. The graph check is not a ctest test: `.github/workflows/babylon.yml` runs it as its own
step. Changing `allowed-deps.txt` is an architecture change and needs an ADR (ADR-0015).

Design rules (naming, interfaces, patterns):
[../Docs/arc42/08-crosscutting/Babylon-Design-Rules.md](../Docs/arc42/08-crosscutting/Babylon-Design-Rules.md).
