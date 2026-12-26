// Added: the Babylon column's mouse capture decision; see stdBabylonMouseCapture.h.
#include "stdBabylonMouseCapture.h"

#include <babylon/platform/Window.h>

#include <std/Babylon/stdBabylon.h>

namespace
{
    const babylon::platform::Window* g_pWindow = nullptr;
    int  g_modalDepth       = 0;
    bool g_bFocused         = true;
    bool g_bControlsActive  = false;
    bool g_bMouseEnabled    = false;
    bool g_bGameplay        = false;
    bool g_bRefused         = false;
    bool g_bRefusedWanted   = false;
    bool g_bDiscardMotion   = false;

    void ResetState()
    {
        g_modalDepth      = 0;
        g_bFocused        = true;
        g_bControlsActive = false;
        g_bMouseEnabled   = false;
        g_bGameplay       = false;
        g_bRefused        = false;
        g_bRefusedWanted  = false;
        g_bDiscardMotion  = false;
    }

    // Follows the context's game window. A window change starts a fresh capture state without
    // touching a window that may already be gone.
    babylon::platform::Window* SyncWindow()
    {
        StdBabylonContext* pContext = stdBabylon_GetContext();
        babylon::platform::Window* pWindow = pContext ? pContext->pWindow : nullptr;
        if ( pWindow != g_pWindow )
        {
            g_pWindow        = pWindow;
            g_bFocused       = true;
            g_bRefused       = false;
            g_bRefusedWanted = false;
            g_bDiscardMotion = false;
        }
        return pWindow;
    }

    // The one function that applies the wanted relative mouse mode to the window.
    void Apply()
    {
        babylon::platform::Window* pWindow = SyncWindow();
        if ( !pWindow )
        {
            g_bRefused       = false;
            g_bDiscardMotion = false;
            return;
        }

        const bool bWanted = g_bControlsActive && g_bMouseEnabled && g_bFocused
            && g_modalDepth == 0 && g_bGameplay;
        const bool bCurrent = pWindow->relativeMouse();
        if ( bWanted == bCurrent )
        {
            g_bRefused  = false;
            if ( !bWanted )
            {
                g_bDiscardMotion = false;
            }
            return;
        }

        // A refused setter is not asked again while the wanted state stays the same; the switch
        // back to the current state clears the refusal so a later change can try again.
        if ( g_bRefused && g_bRefusedWanted == bWanted )
        {
            return;
        }

        if ( pWindow->setRelativeMouse(bWanted) )
        {
            g_bRefused       = false;
            g_bDiscardMotion = bWanted;
        }
        else
        {
            g_bRefused        = true;
            g_bRefusedWanted  = bWanted;
        }
    }
}

extern "C" {

void stdBabylonMouseCapture_Reset(void)
{
    StdBabylonContext* pContext = stdBabylon_GetContext();
    babylon::platform::Window* pWindow = pContext ? pContext->pWindow : nullptr;
    if ( pWindow && pWindow->relativeMouse() )
    {
        static_cast<void>(pWindow->setRelativeMouse(false));
    }

    g_pWindow = nullptr;
    ResetState();
}

void stdBabylonMouseCapture_ControlsActivated(bool bActive)
{
    g_bControlsActive = bActive;
    Apply();
}

void stdBabylonMouseCapture_MouseEnabled(bool bEnabled)
{
    g_bMouseEnabled = bEnabled;
    Apply();
}

void stdBabylonMouseCapture_WindowFocusChanged(bool bFocused)
{
    g_bFocused = bFocused;
    Apply();
}

void stdBabylonMouseCapture_EnterModal(void)
{
    ++g_modalDepth;
    g_bGameplay = false;
    Apply();
}

void stdBabylonMouseCapture_LeaveModal(void)
{
    if ( g_modalDepth > 0 )
    {
        --g_modalDepth;
    }
    Apply();
}

bool stdBabylonMouseCapture_ControlsRead(bool bReadMouse)
{
    g_bControlsActive = true;
    g_bMouseEnabled   = bReadMouse;
    g_bGameplay       = true;
    Apply();

    const bool bDiscard = g_bDiscardMotion;
    g_bDiscardMotion = false;
    return bDiscard;
}

} // extern "C"
