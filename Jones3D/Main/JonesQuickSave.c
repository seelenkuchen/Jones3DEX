#include "JonesQuickSave.h"

#include <Jones3D/Main/JonesMain.h>
#include <Jones3D/Main/JonesMainSys.h>
#include <Jones3D/Play/jonesCog.h>

#include <sith/Devices/sithControl.h>
#include <sith/Dss/sithGamesave.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/General/stdWin95.h>

static bool JonesQuickSave_bF5Active = false;
static bool JonesQuickSave_bF8Active = false;

bool JonesQuickSave_IsAllowed(void)
{
    if ( !jonesCog_g_bEnableGamesave )
    {
        return false;
    }

    const char* pCurFilename = NULL;
    return sithGamesave_GetState(&pCurFilename) == SITHGAMESAVE_NONE;
}

void JonesQuickSave_ResetGlobals(void)
{
    // Added: a key held across a reset must be released before it acts, so seed the press edge
    // state from the key state now.
    JonesQuickSave_bF5Active = stdControl_ReadKey(STDKEY_F5, NULL) != 0;
    JonesQuickSave_bF8Active = stdControl_ReadKey(STDKEY_F8, NULL) != 0;
}

void JonesQuickSave_ProcessFrame(void)
{
    const bool bF5Down    = stdControl_ReadKey(STDKEY_F5, NULL) != 0;
    const bool bF8Down    = stdControl_ReadKey(STDKEY_F8, NULL) != 0;
    const bool bF5Pressed = bF5Down && !JonesQuickSave_bF5Active;
    const bool bF8Pressed = bF8Down && !JonesQuickSave_bF8Active;
    JonesQuickSave_bF5Active = bF5Down;
    JonesQuickSave_bF8Active = bF8Down;

    // Added: a key the player bound to an action, including the developer gamma binding on F5,
    // belongs to that action.
    const bool bSaveKey = bF5Pressed && !sithControl_IsKeyboardKeyBound(STDKEY_F5);
    const bool bLoadKey = bF8Pressed && !sithControl_IsKeyboardKeyBound(STDKEY_F8);
    if ( !bSaveKey && !bLoadKey )
    {
        return;
    }

    // Fixed: the removed Win32 window procedure called the quick save and load keys on their
    // key messages; poll them once per rendered frame instead. Refuse where the pause menu
    // cannot open (dead, cutscene, loading, inventory, console, paused), while saving is
    // disabled, or while a save or restore is pending.
    if ( !JonesQuickSave_IsAllowed() || !JonesMain_CanOpenPauseMenu() )
    {
        return;
    }

    // Added: both keys on one frame save and skip the load.
    if ( bSaveKey )
    {
        JonesMain_OnQuickSaveKey(stdWin95_GetWindow());
        return;
    }

    JonesMain_OnQuickLoadKey();
}
