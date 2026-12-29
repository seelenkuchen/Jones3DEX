# Platform Layer

> **Superseded in part.** This page describes the platform layer built in milestones M3 and M4, where the recovered
> function names were the interface. From M5 on, Babylon defines its own interfaces and these functions become
> adapters ([ADR-0007](../09-decisions/ADR-0007-adapter-between-game-and-babylon.md)). Struct layouts no longer
> need to stay fixed ([ADR-0004](../09-decisions/ADR-0004-drop-binary-compatibility.md)). Milestone M6.3 (2026-11-05)
> removed the Win32, DX9 and DX6 columns ([ADR-0011](../09-decisions/ADR-0011-retire-win32-directx.md)): the Null and
> Babylon columns remain, and Windows builds the Babylon column as a 64-bit program. Where this page names DX9, DX6 or
> Win32 files, it describes the design as it was built in M3; the diagram, the traces, "Where the layer is",
> "Selection" and "File services" describe today's state.

How OpenJones3D separates engine code from Windows and DirectX, so the engine can run on other platforms. Milestone names such as M3.6 refer to stages of the native port.

## Summary

Keep the engine's recovered function names as the interface, select one backend per build, and move platform code below those functions. Replace platform types in shared headers with engine types of the same size, so struct layouts don't change. Dialogs move behind their existing 15 external functions instead of being redesigned.

## SOLID, and what it changes

Structure may change to follow SOLID. Behavior can't change during the layer work, because the regression runs compare against the original.

| Principle | Rule for new and moved code |
|---|---|
| Single responsibility | A file has one job. Win32 UI code and dialog logic get separated. Backend files that mix unrelated jobs may be split |
| Open/closed | A new backend adds a column and changes no engine code |
| Liskov substitution | Each header states its contract, and every backend, including Null, passes the same tests through the interface |
| Interface segregation | Wide headers split by role, so callers include only what they use. For example `std3D.h` into device setup, textures and drawing, and `sound/Driver.h` into playback and 3D positioning. Each split gets decided from real callers when its sub-milestone starts |
| Dependency inversion | Engine code depends on interfaces only. Reaching upward always goes through a registered callback |

**Limits:**
- **Recovered function names stay** where they still fit, because binary comparison uses them. Splitting a header doesn't rename its functions.
- **Link-time selection stays.** Runtime dispatch would add indirection with no need for it.
- **Struct layouts stay** while the layer work needs comparison with the original, and M4 revisits them for 64-bit.
- **No abstractions without a second user.** SOLID isn't a reason to add a table or wrapper that only one backend needs.

## What the separation looks like

The separation is a horizontal cut through the existing modules, not a new module. The downward dependency order in `AGENTS.md` stays. What changes is that each platform-facing module splits into a header above the cut and implementation below it.

```text
  Jones3D   game flow, HUD, inventory, config logic
  sith      gameplay, COG, physics, AI, savegames
  smush     cutscene decoding
  sound     Sound.c, AudioLib.c
  rdroid    rendering pipeline, rdCache
  std       General/: files, config, memory, utilities
  j3dcore   macros, sized types
======================= engine types only above this line =======================
  Interfaces (headers, in std/General since M6.3):
  std3D.h  stdDisplay.h  stdControl.h  stdComm.h  stdWin95.h  stdGob.h
  sound/Driver.h  wkernel.h  wuRegistry.h
======================= the build links exactly one column ======================
  Null (M4), non-Windows            | Babylon (M5): Linux, macOS, 64-bit Windows
  std/Null/*.c                      | the Null files, with std/Babylon/*.cpp in
  sound/DriverNull.c                | place of time, files, input devices, cvars,
  wkernel/wkernelNull.c             | display and 3D rendering; wkernel/wkernelBabylon.cpp
  w32util/wuRegistryNull.c          |
  Jones3D/Platform/Null/            | Jones3D/Platform/Babylon/ (+ Platform/Null/)
---------------------------------------------------------------------------------
  C runtime                         | Babylon Engine (SDL3)
```

Until M6.3 the Win32 + DX9 and Win32 + DX6 columns sat beside these (`Win95/DX9/*.c`, `Win95/DX6/*.c`,
`DriverDX9.c`, `DriverDX6.c`, `Jones3D/Platform/Win32/`, `wkernel.c`, `wuRegistry.c`).

Three rules define the cut:

1. **Code above the line can't name a platform type or include a platform header.** It compiles with no Windows or DirectX headers on the include path.
2. **Code above the line contains no backend `#if`.** `J3D_DIRECTX*`, `_WIN32` and `_MSC_VER` go away there: 47 lines at the design's start. `J3D_DIRECTX*` is gone since M6.3; two lines are left in `std/General`, `std.c`'s x87 control word on MSVC x64 and `stdFile.c`'s text-mode switch (see [File services](#file-services)). Compiler and CRT differences move to `j3dcore`.
3. **Backends follow the same downward order as their module.** A `std` backend can't include anything above `std`, and a `sound` backend can use `rdroid` math, as `DriverDX9.c` did. Files in one column can call each other, as `std3DX9.c` called `stdShaderDX9`, but a column never uses another column, and no backend reaches `sith` or `Jones3D`. All current backend includes follow this.

### Three traces through the cut

**A call going down: reading a key.**

```text
sithControl.c   stdControl_ReadKey(STDKEY_LEFT, &bPressed)      engine number, engine call
---------------------------------------------------------------------------------
stdControlDevicesBabylon.cpp  reads the Babylon input state, indexed by the same number
stdControlDevicesNull.c       reports nothing pressed unless the headless --input script set it
```

**An event coming up: the window is activated.** Lower code can't call `Jones3D` directly, so `Jones3D` registers a function at startup.

```text
SDL3            window focus event, recorded by stdBabylonEvents.cpp
wkernelBabylon  hands each focus change to the callback          wkernel_SetActivateCallback
---------------------------------------------------------------------------------
JonesBabylon.c  JonesMain_OnAppActivate(NULL, bActive)           no HWND, no WM_*
```

**Data crossing: a texture.** The engine holds and sorts textures without knowing what they are.

```text
rdCache.c       tSysTexture* pCachedTexture = pTex->pCachedTexture     can store and pass it
                std3D_DrawRenderList(pCachedTexture, flags, aVerts, ...)  can't look inside it
---------------------------------------------------------------------------------
std3DNull.c     discards it; from M6.6 the Babylon render adapter sees its real texture
```

Until M6.3 the same traces ended in `stdControlDX9.c` (DirectInput), the Win32 window procedure in
`Jones3D/Platform/Win32/` (`WM_ACTIVATE`) and `std3DX9.c` (the real `IDirect3DTexture9*`).

## Patterns

Eight patterns do the separating. Each row says which problem it solves, so a new leak can be matched to its fix.

| # | Pattern | Use it when | In this engine | Status |
|---|---|---|---|---:|
| 1 | Ports and adapters | Always: this is the overall shape | The header is the port, the backend `.c` the adapter | Partly there |
| 2 | Link-time selection | Choosing the implementation of a port | `Libs/std/CMakeLists.txt` drops the Null files the Babylon column replaces (until M6.3 it dropped `*DX6.c` or `*DX9.c`) | Exists |
| 3 | Opaque handle | The engine only stores and passes something | `tSysTexture*`, `tSysWindow` | New for most types |
| 4 | Backend-sized storage | The engine must embed or allocate something it can't read | `tSystemTexture` arrays, `tVSurface.desc` | New |
| 5 | Neutral types, translated at the edge | The engine must read or write the data | `StdVertexTL`, `STDKEY_*` | New |
| 6 | Capability query | The engine asks what a backend can do | `std3D_IsMSAASupported` (declared; no backend defines it since M6.3) | Came back with the Babylon renderer |
| 7 | Registered callback | Lower code must reach upward | `wkernel_SetProcessProc`, `wkernel_SetActivateCallback` | Exists; the window procedure left with M6.3 |
| 8 | Null object | A platform has no such feature, or none yet | Null backend, null dialogs | New |

### 1. Ports and adapters

The port is the header, written in engine terms. The adapter is a backend that translates those calls to one platform API. The engine depends only on ports, and an interface counts as proven once two adapters implement it with no `#ifdef` in its callers.

### 2. Link-time selection

Each port has one implementation in a given build, chosen by CMake, with no runtime dispatch.

```cmake
if (J3D_PLATFORM_BABYLON)
    list(FILTER SOURCES EXCLUDE REGEX "stdPlatformTimeNull\\.c$")
```

- **Why not function-pointer tables:** a table would hide the recovered symbol names that hooks and binary comparison use, and would add an indirect call to hot paths. Nothing needs to swap backends at runtime.
- **Existing exception:** `tHostServices` is a real function-pointer table for logging, memory and file services. It is recovered engine behavior, so it stays, and it doesn't get new platform functions.

### 3. Opaque handle

The shared header declares a struct and never defines it. The engine can hold the pointer, but dereferencing it is a compile error. Only the backend knows the real type. The DX9 backend did it this way until M6.3:

```c
// Shared header
typedef struct sSysTexture tSysTexture;

// Libs/std/Win95/DX9/stdSysTypesDX9.h, first include in DX9 code
#define sSysTexture IDirect3DTexture9
```

In DX9 code the tag names the real type, so that code needs no casts and doesn't change. A pointer has the same size as before, so struct layouts don't move. This covers `tSysSurface`, `tSysTexture`, `tSysDevice3D`, `tSysDisplayDevice`, `tSysSoundBuffer`, `tSysWindow` and `tSysHandle`.

### 4. Backend-sized storage

An undefined struct can't be embedded by value, and four are embedded today:

| Field | Type | Where |
|---|---|---|
| `tVSurface.desc` | `tSysSurfaceDesc` | `Libs/std/types.h:380` |
| `StdDisplayDevice.caps` | `tSysDisplayDeviceCaps` | `Libs/std/types.h:434` |
| `Device3D.d3dDesc` | `tSysDevice3DDesc` | `Libs/std/types.h:466` |
| `StdTextureFormat.ddPixelFmt`, `tSystemTexture.format` | `tSysPixelFormat` | `Libs/std/types.h:568`, `:405` |

`tSystemTexture` also has different fields per backend, behind an `#ifdef` at `Libs/std/types.h:398`. The engine has to know its size, because `rdMaterial.c:153` and `sithMaterial.c:536` allocate arrays of it, and `rdCache.c:315` reads its `pCachedTexture` field.

The fix is a byte array of the right size above the line, and the real type below it. The size comes from a header in the selected backend's directory, which defines numbers only: today `Libs/std/Null/stdBackendTypes.h`, which both columns use. The DX9 backend did it this way until M6.3:

```c
// Libs/std/Win95/DX9/stdBackendTypes.h, found through the backend's include path
#define STD_SYS_SURFACEDESC_SIZE 32
#define STD_SYS_ALIGN            4

// Libs/std/types.h
#if !defined(STD_SYS_BACKEND_TYPES)
typedef struct sSysSurfaceDesc { _Alignas(STD_SYS_ALIGN) uint8_t aData[STD_SYS_SURFACEDESC_SIZE]; } tSysSurfaceDesc;
#endif

// Libs/std/Win95/DX9/stdSysTypesDX9.h, first include in DX9 code
#define STD_SYS_BACKEND_TYPES
typedef D3DSURFACE_DESC tSysSurfaceDesc;
static_assert(sizeof(D3DSURFACE_DESC) == STD_SYS_SURFACEDESC_SIZE, "backend size must match");
```

- **Why not a pointer to separately allocated state:** that changes the layout and adds an allocation per texture. This way the layout stays byte-identical.
- **Backend code doesn't change.** It keeps reading fields like `pBuf->surface.desc.Width`.
- **Size checks:** the `static_assert`s in the backend header replace the commented-out size checks in `std/types.h`.

### 5. Neutral types, translated at the edge

When the engine really uses the contents, it gets its own definition, and the backend converts or checks that it matches.

| Data | Engine definition | How the backend adapts |
|---|---|---|
| Vertices | `StdVertexTL`, same 32 bytes | The DX backends used the same layout, and a size check proved it. Other backends copy |
| Key codes | `STDKEY_*`, same numbers as DirectInput | The DX backends used them directly, with `static_assert(STDKEY_X == DIK_X)`. Other backends translate |
| Colors | `uint32_t`, `0xAARRGGBB` | The DX backends passed them through. Other backends swizzle |
| Thumbnails | Pixel buffer | The backend converts from `HBITMAP` |

### 6. Capability query

Code above the line must not read a backend's capability struct. It asks a function, and the backend answers. For example, until M6.3 `JonesMain_CurDisplaySupportsBPP` and its copy in `jonesConfig.c` read `d3dDesc.dwDeviceRenderBitDepth` inside `#if defined(J3D_DIRECTX6)`. The function that remains answers 24 and 32 bpp without a device query (`JonesMain.c:2496`).

```c
/** Returns whether the 3D device can render at the given bit depth. */
bool std3D_DeviceSupportsBitDepth(const Device3D* pDevice, size_t bpp);
```

The backend owns the check, and the `#if` goes away from both callers. The two callers don't treat every depth alike, so M3.6 reads both and keeps each caller's results unchanged.

### 7. Registered callback

Dependencies only go down, so lower code reaches upward through a function that upper code gave it. `wkernel` already does this. It needs two fixes:

- **`WKERNELWNDPROC` leaks `HWND`, `UINT`, `WPARAM` and `LPARAM`.** The window procedure moved to `Jones3D/Platform/Win32/` (removed in M6.3), and the engine side got `JonesMain_On*` functions, which the Babylon column calls through `wkernel_SetActivateCallback`.
- **`stdConfig.c` calls `wuRegistry_*` directly,** which breaks the layering. `Jones3D` registers a fallback reader at startup and the read order stays the same.

### 8. Null object

A backend that does nothing, but honors the interface's contract: draws are discarded, no key is ever pressed, a dialog returns its documented default. Callers never test for it. It makes M4 possible, gives tests a backend with no device, and is the proof that an interface doesn't secretly need one platform.

### Moving code as a block

Not a separation pattern, but the choice for dialogs. `jonesConfig.c` and `JonesDialog.c` were Win32 UI with a small external surface, so they moved below the line as they were. Their 15 functions became the interface. Their logic was split from the UI for the M7 in-game screens; the Win32 dialog files went with the rest of the Win32 layer in M6.3, and the screens live in `Jones3D/Platform/Babylon/` ([In-Game-Menus.md](In-Game-Menus.md)).

## How the separation is enforced

| Check | Catches | When |
|---|---|---|
| `Scripts/checkboundary.py --check` | Platform names and includes above the line, per file. The allowlist can only shrink | Every slice |
| Compile with no platform headers | What the text check can't see, such as names arriving through `j3d.h` | Passed at M5: the native (Linux) build compiles every game file except the Windows backends with no Windows or DirectX headers available |
| Null backend links | Interfaces that are incomplete or depend on one platform | M4 |
| Per-backend `static_assert`s | Size, layout and key number drift | Every build |
| Tests through the interface | Behavior that differs between backends | Every slice |

The M5 run of the compile check (2026-11-04): of the tracked game `.c` files outside tests, `Libs/external`
and the Win32, DX6 and DX9 backend directories, the native build leaves out only these Windows backend files:
`Libs/sith/Dss/sithGamesaveWin32.c`, `Libs/smush/insane/Sound/Dsnd.c`, `Libs/smush/insane/Timer/TimerWin32.c`,
`Libs/sound/DriverDX6.c`, `Libs/sound/DriverDX9.c`, `Libs/std/Win95/stdBmpWin32.c`, `stdComm.c`,
`stdConsole.c`, `stdFileUtilWin32.c`, `stdPlatformWin32.c`, `stdWin95.c`, `Libs/w32util/wuRegistry.c` and
`Libs/wkernel/wkernel.c` (plus `Jones3D/Platform/Babylon/JonesBabylon.c`, which only the Babylon column
builds). Everything else compiles on Linux, where no platform header exists, so nothing above the line needs
one. The game CI job on Linux and macOS (M5.15) repeats the check on every push.

Since M6.3 all of those Windows backend files are gone, `TimerWin32.c` last (M6.8: the Babylon column's SMUSH
timer is the polled `TimerPolled.c` on every host), and `Scripts/checkboundary.py` reports 0 matches above the line.

## Wrong ways to cross the line

These are refused in review, even when they would pass the check:

- **A getter that hands out the platform object.** `std3D_GetD3DDevice` and `SoundDriver_GetDSound` move to private headers.
- **Passing a platform object through the interface.** `SmushPlay_SysStartup(HWND, tDirectSound*)` gets this from `JonesMain.c:2024`, and needs its own fix in M3.3.
- **One parameter with two meanings.** `Sound.c:451` casts its `hwnd` argument to `tDirectSound*` when `SOUNDOPEN_HWNDISDIRECTSOUND` is set.
- **A renamed platform type.** `typedef HWND tSysWindow` hides the name, but the header still needs `windows.h`.
- **Backend-specific batch functions called from upper modules,** as `origin/OpenGL` does. See "Batching".

## Measurements

| Module, at the design's start | Check matches, 1,926 total | No-headers compile errors, 4,415 total |
|---|---:|---:|
| `Jones3D` | 1,507 | 3,266 |
| `Libs/sith` | 208 | 554 |
| `Libs/std` | 93 | 349, plus 22 in `Win95` headers |
| `Libs/smush` | 54 | 149 |
| `Libs/sound` | 35 | 11 |
| `Libs/rdroid` | 21 | 44 |
| `Libs/j3dcore` | 8 | 13 |

`jonesConfig.c` alone is 1,103 check matches and 2,472 errors. Compile errors include cascades, so they show where the work is, not how much of it. 47 lines above the backends test `J3D_DIRECTX*`, `_WIN32` or `_MSC_VER`.

## Where the layer is

- **Interface:** `Libs/std/General/*.h` (`std3D.h`, `stdDisplay.h`, `stdControl.h`, `stdComm.h`, `stdConsole.h`, `stdWin95.h`, `stdKeys.h`, `stdGob.h` and the rest), `Libs/sound/Driver.h`, `Libs/wkernel/wkernel.h`, `Libs/w32util/wuRegistry.h`. The `std` headers lived in `Libs/std/Win95/` until M6.3 moved them to `General` with the files every column uses.
- **Backends:** `Libs/std/Null/`, `Libs/std/Babylon/`, `Libs/sound/DriverNull.c`, `Libs/wkernel/wkernelNull.c` and `wkernelBabylon.cpp`, `Libs/w32util/wuRegistryNull.c`, and the entry points in `Jones3D/Platform/Null/` and `Jones3D/Platform/Babylon/`. The Win32, DX6 and DX9 backends (`Libs/std/Win95/`, `Libs/sound/DriverDX*.c`, `Jones3D/Platform/Win32/`) went in M6.3.
- **The check** skips only backends and platform `.c` files, so leaks in interface headers count.

## Selection

Build time, as DX6 and DX9 worked: one implementation linked per build, chosen in CMake. No function-pointer tables. `tHostServices` stays as it is. This keeps the original symbol names, which comparison with the decompilation relies on.

M5 added a third column the same way: `-DJONES3D_PLATFORM_BABYLON=ON` builds the Null column with some files
replaced by adapter files on the Babylon Engine (time, files, input devices, the wkernel event loop, the
simulation cvars, and since M6.6/M6.7 the display and 3D renderer). Where a Null file has device code mixed with
engine logic, it was split first so the column can replace the device part only: `stdPlatformTimeNull.c`,
`General/stdFile.c`, `stdControlDevicesNull.c` behind `stdControlNull.h`, and `stdCvarNull.c` behind
`stdCvarNull.h`. Inside the Babylon column the backends (SDL3 or Null) are chosen at startup by the composition
root (ADR-0016).

Since M6.3 these two are the only columns: Null on non-Windows hosts (the default there), Babylon on Linux and
macOS with `-DJONES3D_PLATFORM_BABYLON=ON`, and Babylon on Windows, where it is the default and only choice.
Configuring Windows with the option `OFF` or for 32-bit is a configure error. On Windows the column uses the
real Microsoft CRT instead of the `j3dcrt` shim.

<a id="movies"></a>
## Movies (SMUSH)

The Null column skips movies: `DsndNull.c` publishes no `SNDDRIVER`, the sound module fails to start and
`SmushPlay_SysStartup` never succeeds. The Babylon column (M6.8) plays them; since M7.4 the sound driver pushes
their audio into a Babylon stream ([Sound-System.md](Sound-System.md)):

- **Sound driver:** `DsndBabylon.cpp` publishes `SNDDRIVER=insane_dsnd` with Dsnd.c's interface, services and block
  schedule; the play position comes from the timer clock at the 22050 Hz stereo 16-bit stream format, and each due
  block is mixed and pushed into a Babylon stream voice.
- **Pacing:** frames advance on the timer: the player's one-shot tick timer fires after `interval2` (79545 PC-timer
  ticks at 15 fps, corrected by the lead), and its pace timer counts the lead. The sound engine syncs the pace timer to
  the audio it consumed (`sound_Advance`, `timer_Sync`). The stream's play position also comes from the timer clock, so
  both clocks are the timer clock and the pace is the timer's.
- **Timer:** `TimerPolled.c` runs the original 60 Hz tick schedule (1000/60 ms with the remainder carried) on
  `stdPlatform_GetTimeMsec`, without a thread: `animplay_Pace` and `timer_Wait` call `timer_Update`, which delivers the
  due ticks on the caller's thread and sleeps 1 ms when none was due (so the headless virtual clock moves too). A
  backlog over one second (a stall) is dropped. The Null column keeps the pthread tick thread `TimerNull.c`.
- **Skip:** the intro window procedure's skip keys (Enter, Escape, left mouse button up) reach `JonesMain_OnSkipIntro`
  through `wkernel_SetIntroSkipCallback`, which `JonesMainSys_UseIntroWindowProc` installs.

<a id="run-log"></a>
## Run log

Every run of the Babylon column writes `JonesLog.txt` into the user directory, to be sent in after a crash
([what is in it](../../Jones.cfg.md#log-file)). `Libs/std/General/stdRunLog.h` is the C interface; the Null column
implements it with functions that do nothing.

```text
game log (STDLOG_*, SITHLOG_* ...) -> JonesRunLog.c (filter) -> stdRunLog_Write --+
babylon::log ------------------------------------------------------- sink -------+--> StdRunLogWriter -> JonesLog.txt
SDL's log -> platform::SdlLogCapture ------------------------------- sink -------+
```

- **One writer.** `StdRunLogSession` lives in the composition root, from before the platform is created until after it
  is gone. It keeps messages in memory until the user directory is known; `log.mode` only changes what the game adds.
- **The game's side.** `JonesRunLog_Install` puts functions in front of the host services' five print functions, which
  still get every message. `JonesRunLogFilter.c` decides by level and source file what the run log takes.
- **Threads.** SDL and Babylon can log on any thread, and the game log's text buffers are shared, so their messages go
  to the writer directly; the writer has its own lock and calls neither SDL nor either log. Babylon records that
  `stdBabylonLogSink.cpp` also passes on to the game log are not written twice.
- **Size.** `stdRunLogFile.h` never writes a line that would pass the limit: it first copies the newest part of the file
  down behind the kept beginning and cuts the rest. Every line goes to the operating system at once, without a sync.
- **Privacy.** `stdRunLogRedact.h` replaces the user directory, the home folder (`files::FileSystem::homePath`) and the
  account name in paths before a line is written.
- **No feedback.** Its clock is its own, and nothing of it reaches the simulation.

<a id="lost-graphics-card"></a>
## A graphics card that stops responding

The Babylon device reports a loss ([5.2](README.md)); the adapter and the game end the run. The game does not create the
device again.

- **Noticing.** `stdDisplay_IsDeviceLost` is the C query. A lost device is also a quit request that stays
  (`stdBabylonEvents`), so menus, dialogs and cutscenes leave their loops the way they do when the window closes.
  `JonesMain_Process` ends the game loop and neither saves nor loads any more.
- **Telling.** `JonesDeviceLost_Report` shows one box of the operating system, after leaving fullscreen, and holds back
  every later error box. The headless runner writes the text to stderr only.
- **Ending.** The normal shutdown runs first, so changed settings are saved. `JonesDeviceLost_EndProcess` then writes the
  last line of the run log and ends the process with exit code 1 through `std::_Exit`: no destructors and no exit
  handlers, because the graphics driver has some that can wait for the card for ever.

What SDL GPU 3.4.18 still leaves open, because the first call that meets a hung card is made before anyone can know:

| SDL call | On a card that hangs |
|---|---|
| `SDL_WaitAndAcquireGPUSwapchainTexture`, `SDL_WaitForGPUFences` (readback), `SDL_SetGPUSwapchainParameters`, `SDL_WaitForGPUIdle` | Block until the driver gives the device up. Windows does that after about two seconds by default; a driver that never does blocks the game for good |
| `SDL_PushGPU*UniformData` and binding a pipeline, on Vulkan | Crashes when the device is lost between the last successful call and this one: SDL uses the uniform buffer it could not create. On Direct3D 12 our [SDL patch 0003](../09-decisions/ADR-0017-babylon-toolchain-and-dependencies.md#sdl3-patches) skips the draws instead |
| `SDL_CreateGPUTexture` on Vulkan | Destroys the image twice when it gets no memory, also without a loss |
| `SDL_MapGPUTransferBuffer` of a download buffer on Direct3D 12 | Ignores the driver's error and returns an undefined pointer |
| `SDL_CreateWindow` after the loss | Can crash, because the lost device still listens to the old window's resize events. The game creates no window after a loss |
| Ending the process | The driver's own unload code still runs on Windows |

<a id="file-services"></a>
## File services

The game reads and writes host files through `stdFileOpen`, `stdFileRead`, `stdFileGets` and the other `tHostServices`
file functions. The Null column implements them on the C runtime in `Libs/std/General/stdFile.c`, the Babylon column
on the Babylon file system in `Libs/std/Babylon/stdFileBabylon.cpp`. Both keep the contract the original had on the
Microsoft C runtime:

- **Text-mode reads translate line ends.** A read open without `b` (`"r"`, `"rt"`) hands out `"\r\n"` as `"\n"`.
  A lone `"\r"` stays, and a Ctrl-Z (`0x1A`) ends the data until the next seek. `stdConffile` (`.ndy`, `.cog`,
  `.3do`, `.key` and the other text resources) opens with `"r"` and `stdStrTable` with `"rt"`, so their parsers see
  loose CRLF files without `"\r"`, as on retail Windows. Before this, the Linux and macOS builds kept a trailing
  `"\r"` on such lines.
- **Positions stay byte offsets** in the file: `stdFileTell` and `stdFileSeek` count bytes, not translated characters.
- **Writes and binary opens are byte-exact** on the handles that translate reads themselves (the Null column on
  non-Windows and the Babylon adapter). On Windows the Null file wrapper leaves both directions to the Microsoft CRT.
- **Files served from GOBs are unchanged:** the game opens them with `"rb"`, as in retail.

On Windows the Null file wrapper leaves the translation to the Microsoft CRT; everywhere else, and in the Babylon
adapter on every host, the read handle translates itself. The tests are `std` `TestFileTextModeReadsCrLfAsLf` and
`std.Babylon` `TextModeReadsCrLfAsLf`.

## Names

Recovered names stay wherever they fit: `std3D_`, `stdDisplay_`, `stdControl_`, `stdComm_`, `wkernel_`, `wuRegistry_`, `Sound_`. A signature changes only where it leaks a platform type.

The hook machinery (`J3D_HOOKFUNC`, `j3dhook.h`) and the injected build were removed with binary compatibility ([ADR-0004](../09-decisions/ADR-0004-drop-binary-compatibility.md)).

## Types

All replacements keep size and layout on 32-bit, checked by the existing `static_assert`s.

| Today | Replacement | Note |
|---|---|---|
| `HWND`, `HANDLE`, `HDC`, `HBITMAP`, `HFONT` | `tSysWindow`, `tSysHandle` and so on: pointers to declared but undefined structs | Backends map the tag to the real type. Follows the `tSys*` pattern |
| `IDirect3DTexture9` and other `tSys*` interface pointers | The same `tSys*` names, as opaque structs | The shared header no longer picks a type by backend |
| `tSysSurfaceDesc`, `tSysDisplayDeviceCaps`, `tSysDevice3DDesc`, `tSysPixelFormat`, embedded by value | The same names, as backend-sized byte arrays | See pattern 4 |
| `tDirectSound` in `sound/Driver.h` | Moves to a private DX header, or becomes an opaque handle where `Sound.c` and `SmushPlay` still pass it | M3.3 decides. |
| `DWORD`, `WORD`, `BYTE`, `LONG` in shared structs | `uint32_t`, `uint16_t`, `uint8_t`, `int32_t` | Same size on 32-bit |
| `DPID` | `typedef uint32_t DPID`, keeping the recovered name | Also keeps the struct size on 64-bit |
| `GUID` | `tSysGuid`, 16 bytes | Used in device and player structs |
| `D3DCOLOR` | `uint32_t`, documented as `0xAARRGGBB` | A guarantee for backends that swizzle |
| `D3DTLVERTEX`, `LPD3DTLVERTEX` | `StdVertexTL`, same 32-byte layout | DX backends cast, with a size check |
| `LPWORD` | `uint16_t*` | |
| `WAVEFORMATEX` in `sound/types.h` | Engine struct, same layout | |
| `RECT`, `POINT` | Stay private to Win32 dialog code | Only dialog state uses them |

`j3d.h` and `std/types.h` lose their platform includes. Win32 backends include platform headers themselves.

## Subsystems

The M3 plan per subsystem, as built then. The Win32 and DirectX sides it names went in M6.3.

| Subsystem | Interface | What changes |
|---|---|---|
| Time | `stdPlatform_GetTimeMsec`, `stdPlatform_InitHighResTimer` | `timeGetTime` and `QueryPerformance*` move to a Win32 file |
| Timer thread | `TimerSys.h` under `smush/insane/Timer/Timer.c` | Done: the thread is gone on the Babylon column, `TimerPolled.c` polls the platform clock (see [Movies](#movies)) |
| Files and search | `stdFileUtil_*`, unchanged | `FindFirstFile` moves down. `FindFileData.handle` becomes `tSysHandle` |
| GOB mapping | `stdGob_*` | `Gob`'s `HANDLE` and `LPVOID` fields become engine types |
| Registry and config | `wuRegistry_*` | `stdConfig.c` falls back to the registry. It gets a callback set by `Jones3D`, which removes the `std -> w32util` break and keeps the read order |
| Input | `stdControl_*`, with `STDKEY_*` | See below |
| Sound | `SoundDriver_*`, already a boundary | `tSysSoundBuffer` becomes opaque. `Sound.c`'s one test goes |
| Cutscene sound | `SNDDRIVER`, which `Engine.c` already uses | `Dsnd.c` is a backend as a whole, and another platform replaces the file: `DsndBabylon.cpp` on the Babylon column since M7.4, `DsndNull.c` on the Null column |
| Window and lifecycle | `wkernel_*` | See below |
| Dialogs | `jonesConfig_*`, `JonesDialog_*` | See below |
| Thumbnails | `stdBmp_Load`, `sithGamesave_*Thumbnail` | Done: the portable `sithGamesaveThumbnail.c` reads the back buffer through `stdDisplay`'s lock and keeps the 128 x 96 RGB image in memory for every column |
| Renderer | `std3D_*`, `stdDisplay_*` | See below |
| Networking | `stdComm_*` | Types only. A null backend in M4 reports no game |

**Input.** `STDKEY_*` constants replace `DIK_*` in `sithControl.c`, `JonesHud.c`, `JonesDisplay.c`, `JonesMain.c` and `jonesConfig.c`, with the same numbers. The values are treated as a contract, because stored control settings may depend on them; M3.2 confirms where they're stored. The Win32 backend checks each with `static_assert(STDKEY_X == DIK_X)`. Other backends translate into these numbers.

**Window.** `JonesMain.c` handles about a dozen `WM_` messages in its window procedure. The Win32 part moves to `Jones3D/Platform/Win32/` and calls platform-neutral `JonesMain_On*` functions for activate, close and similar events, in the same order. `wkernel_Run`'s `WinMain` parameters move to the Win32 entry point.

**Dialogs.** Outside its own file, the code uses only these from `jonesConfig`: `Startup`, `Shutdown`, `UpdateCurrentLevelNum`, `GetLoadGameFilePath`, `GetSaveGameFilePath`, and `ShowControlOptions`, `ShowDialogInsertCD`, `ShowDisplaySettingsDialog`, `ShowExitGameDialog`, `ShowGameOverDialog`, `ShowGamePlayOptions`, `ShowLevelCompletedDialog`, `ShowMessageDialog`, `ShowSoundSettingsDialog`, `ShowStatisticsDialog`. From `JonesDialog`, 3 names are used. So `jonesConfig.c` and `JonesDialog.c` move as they are to `Jones3D/Platform/Win32/`. The header keeps these functions with engine types. Null versions return each dialog's documented default. The logic the in-game UI needs was extracted for the M7 screens ([In-Game-Menus.md](In-Game-Menus.md)).

**Renderer.** See the example below. Debug and device accessors such as `std3D_GetD3DDevice`, `stdDisplay_GetDirect3D`, `stdDisplay_GetSystemDevice` and `std3D_D3DGetStatus` move to a private DX header. `std3D_SetProjection` and `stdDisplay_RemoveBufferClipper` return a plain `int`, with 0 for success. Their only known caller ignores the projection result.

## Batching

Batching happens below `std3D`. A backend may defer draws, as long as they appear in submission order by `std3D_EndScene`. `rdCache_Flush` stays one code path for every backend, and DX9 kept drawing immediately.

`origin/OpenGL` went the other way: `#ifdef J3D_OPENGL` in `rdCache.c`, `sithRender.c`, `sithShadow.c` and the primitives, and batch functions such as `std3D_DrawModelBatch`. Some of that serves instancing, per-pixel lighting and sky shaders, which need data `std3D_DrawRenderList` doesn't receive. Those features become additive functions when requested. **Unverified:** whether a backend that sees only the current calls performs well enough. `rdCache` already groups by texture, and M6 finds out.

## Example headers

As written for M3; the DX9 and DX6 sides they mention went in M6.3.

**Time:** no caller changes.

```c
/** Milliseconds since an unspecified start. Monotonic, and wraps at 2^32. Valid after stdPlatform_InitServices. */
unsigned int stdPlatform_GetTimeMsec(void);
```

Win32 uses the existing timer code, and null a monotonic clock. **Must not change:** tick source and resolution on Win32.

**Input:** callers change a constant's name, not its number.

```c
// Values equal the DirectInput scan codes. Stored control settings may depend on them.
#define STDKEY_ESCAPE 0x01
#define STDKEY_RETURN 0x1C
#define STDKEY_LEFT   0xCB

// Unchanged, from Libs/std/General/stdControl.h:303.
int J3DAPI stdControl_ReadKey(size_t keyNum, int* pbPressed);
```

DX9 and DX6 keep their DirectInput code, and null reports nothing pressed. **Must not change:** key numbers and read order.

**Renderer:** callers change a type's name, not its layout.

```c
typedef struct sStdVertexTL
{
    float sx, sy, sz, rhw;
    uint32_t color;    // 0xAARRGGBB
    uint32_t specular; // 0xAARRGGBB
    float tu, tv;
} StdVertexTL;
static_assert(sizeof(StdVertexTL) == 32, "sizeof(StdVertexTL) == 32");

typedef struct sSysTexture tSysTexture; // Owned by the backend

/**
 * Submits indexed triangles. May draw now or later, and draws appear in submission order by std3D_EndScene.
 * The arrays need only stay valid during the call. Call between std3D_StartScene and std3D_EndScene.
 */
void J3DAPI std3D_DrawRenderList(tSysTexture* pTex, Std3DRenderState rdflags, StdVertexTL* aVerts, size_t numVerts, uint16_t* aIndices, size_t numIndices);
```

The parameters match `Libs/std/General/std3D.h:48`, with only the platform types replaced. DX9 sees the real types and draws now. Null discards. A deferred backend copies. No caller needs an `#ifdef`. **Must not change:** draw order and render states on DX9.

## Beyond Windows: seen early, solved in M4

- **Standard C through `windows.h`:** `atoi`, `rand`, `errno` and more. M3.0 adds real includes.
- **Microsoft CRT:** `sscanf_s` (58 uses), `vsnprintf_s`, `strncpy_s`, `strnlen_s`, `fopen_s`, `strcmpi`. A shim in `j3dcore`, matching Microsoft's truncation behavior, with tests. `sscanf_s` takes buffer sizes as extra arguments, so it needs a real wrapper.
- **Size assertions:** 136 `sizeof` checks fail on 64-bit. They hold only for 32-bit layouts, so they become 32-bit-only, and on-disk data gets separate fixed-layout structs.

## Design inputs

- **`origin/OpenGL`:** it adds `Libs/std/Win95/GL/` and, in `std3D.h`, batch functions behind `#ifdef`s. **Take:** its idea of backend files beside DX9. **Avoid:** `#ifdef`s in upper modules, and bypassing `std3D_DrawRenderList`. **Unverified:** its quality, since it hasn't been run.
- **OpenJKDF2:** the same engine family, whose README reports 64-bit Linux, macOS and Windows with SDL and OpenGL 3.3. So this kind of port is known to work. **Take:** keeping original names, and platform directories. **Avoid:** its `#ifdef SDL2_RENDER` in shared headers, and keeping Windows names like `LPCSTR` in them. Only its headers and README were read. It appears to carry a permissive license for its own code, but it should be checked before copying anything beyond ideas.
