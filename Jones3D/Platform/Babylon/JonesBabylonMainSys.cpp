// Added: the Babylon column's JonesMainSys services whose Win32 originals act on the game window.
// PostCloseMessage records the same quit request a platform QuitRequested or a close of the game
// window records, so the next wkernel quit check ends the loop as the Win32 PostMessage(WM_QUIT)
// did. ShowFatalMessage keeps the stderr line and also shows the platform message box in the
// windowed run. The other JonesMainSys_* functions still come from JonesPlatformNull.c.
#include <cstdio>

#include <Jones3D/Main/JonesMain.h>
#include <Jones3D/Main/JonesMainSys.h>
#include <Jones3D/Platform/Babylon/JonesBabylon.h>
#include <Jones3D/Platform/Babylon/JonesDeviceLost.h>

#include <babylon/platform/Platform.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>

namespace
{
    bool g_bSetupRequested = false;
}

extern "C" int JonesMainSys_PostCloseMessage(void)
{
    stdBabylonEvents_RequestQuit();
    return 1;
}

extern "C" void JonesBabylon_RequestSetup(void)
{
    g_bSetupRequested = true;

    // Added: the same close the main menu's Quit posts. Every modal loop returns and the run ends
    // as a user quit, which mainWindowed.cpp turns into the setup rerun.
    static_cast<void>(JonesMainSys_PostCloseMessage());
}

extern "C" bool JonesBabylon_IsSetupRequested(void)
{
    return g_bSetupRequested;
}

extern "C" void JonesBabylon_ClearSetupRequested(void)
{
    g_bSetupRequested = false;
}

extern "C" int JonesMainSys_ShowFatalMessage(const char* pText, const char* pTitle, bool bIconStop)
{
    // Added: the text always goes to stderr, exactly as the Null column does, so the log is the
    // same in every run.
    fprintf(stderr, "%s: %s%s\n", pTitle ? pTitle : "", pText ? pText : "",
        bIconStop ? " [Fatal]" : "");

    // Added: without the graphics card this error only follows from its loss, so the player gets that
    // message, and the process ends here: the caller would stop in the debugger break next.
    if ( JonesDeviceLost_Report() )
    {
        JonesDeviceLost_EndProcess();
    }

    // Added: the windowed run also shows the native box, like the error dialogs before rendering
    // works. The headless run has no game window, so it keeps the stderr line only.
    StdBabylonContext* pContext = stdBabylon_GetContext();
    if ( pContext && pContext->pPlatform && pContext->pWindow )
    {
        static_cast<void>(pContext->pPlatform->showMessageBox(
            pTitle ? pTitle : "", pText ? pText : ""));
    }

    // Returns IDOK (1), the value the Windows MessageBox returns when its default OK button
    // closes the box.
    return 1;
}

extern "C" int JonesBabylon_StartupExitCode(int startupResult)
{
    // Added: a user quit from the main menu is a normal exit. The main menu reports its own
    // startup result, kept distinct because a real failure also requests a window close.
    if ( startupResult == JONESMAIN_STARTUP_USERQUIT )
    {
        return 0;
    }

    // The recovered convention: 0 is success, any failure is nonzero.
    return startupResult ? 1 : 0;
}
