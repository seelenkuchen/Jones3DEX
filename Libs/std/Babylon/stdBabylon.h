// Added: the Babylon column's adapter context. The composition root (Jones3D/Platform/Babylon/main.cpp)
// owns every object it points to, fills it in and installs it with stdBabylon_SetContext before any
// engine code runs; adapter files read it through stdBabylon_GetContext.
#ifndef STD_STDBABYLON_H
#define STD_STDBABYLON_H
#ifndef __cplusplus
#error "stdBabylon.h is C++ only: it names babylon::time and babylon::cvars types and holds the adapter's one context pointer."
#endif

#include <babylon/cvars/Registry.h>
#include <babylon/files/FileSystem.h>
#include <babylon/platform/NullPlatform.h>
#include <babylon/platform/Platform.h>
#include <babylon/time/Clock.h>
#include <babylon/time/NullClock.h>

#include "stdBabylonLogSink.h"

namespace babylon::render
{
    class Device;
}

namespace babylon::audio
{
    class Device;
}

struct StdBabylonContext
{
    babylon::time::Clock*     pClock;        // real clock; never null while installed
    babylon::time::NullClock* pVirtualClock; // the headless run's virtual clock; never null while installed
    babylon::files::FileSystem* pFileSystem; // never null while installed
    babylon::platform::Platform* pPlatform;  // never null while installed
    babylon::platform::NullPlatform* pScriptPlatform; // the headless runner's queue, or nullptr
    babylon::platform::Window* pWindow;      // the game window, or nullptr (headless)
    babylon::cvars::Registry* pCvars;        // never null while installed
    // The render device stdDisplay presents and std3D draws with (stdRenderBabylon.h), or nullptr:
    // stdDisplay_Startup and std3D_Startup then fail.
    // The composition root creates it after the window and destroys it before the window.
    babylon::render::Device* pRenderDevice;
    // The sound output the Babylon sound driver (Libs/sound/Babylon/DriverBabylon.cpp) plays on, or
    // nullptr: sound then runs silently, every driver call still honoring its contract like the Null
    // driver. The composition root creates it after the render device and destroys it after the run.
    babylon::audio::Device* pAudioDevice;
};

// Installs the context (nullptr uninstalls). The pointer must stay valid until it is uninstalled.
void stdBabylon_SetContext(StdBabylonContext* pContext);

// The installed context, or nullptr.
StdBabylonContext* stdBabylon_GetContext();

// The installed context; with none, prints "ERROR: <pFunction>: no Babylon platform context
// installed!" to stderr and aborts: every caller needs the context and cannot recover.
StdBabylonContext& stdBabylon_RequireContext(const char* pFunction);

// True when a context with a render device is installed and that device is lost (Device::isLost()).
bool stdBabylon_IsRenderDeviceLost();

// True while the headless virtual clock is latched (stdPlatformNull_UseVirtualClock).
// Presentation waits must stay off then, so nothing in a headless run depends on
// wall-clock pacing.
bool stdBabylon_VirtualClockActive();

// Adapter-internal: stdPlatformTimeBabylon.cpp latches the virtual clock through
// these, so a test build without that file still links the query above.
void stdBabylon_SetVirtualClockActive(bool bActive);

// Forwards Babylon's warnings and device information to the game log, so a platform, renderer or
// gamepad problem is visible where users already look instead of being dropped. The composition
// root attaches the sink before it creates the Babylon platform and detaches it on shutdown;
// attaching twice is a no-op. Records that arrive before stdStartup installs the host services are
// buffered (up to 128) and written by stdBabylon_FlushLogSink() (stdBabylonLogSink.h), which the
// game startup calls right after stdStartup.
void stdBabylon_AttachLogSink(void);
void stdBabylon_DetachLogSink(void);

#ifdef J3D_TEST
// Test-only: clears the virtual-clock latch of stdPlatformTimeBabylon.cpp, which is a
// file-static that a test cannot otherwise reset. Defined only when J3D_TEST is set.
void stdPlatformTimeBabylon_ResetForTest();
#endif

#endif // STD_STDBABYLON_H
