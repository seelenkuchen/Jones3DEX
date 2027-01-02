// Added: the switch of the Faster moves option; see sithFasterMoves.h.
#include "sithFasterMoves.h"

#include <std/General/stdConfig.h>

#if defined J3D_QOL_IMPROVEMENTS && !defined J3D_SPEEDRUN_BUILD
#define SITHFASTERMOVES_SUPPORTED 1
#else
#define SITHFASTERMOVES_SUPPORTED 0
#endif

static int sithFasterMoves_bEnabled = SITHFASTERMOVES_SUPPORTED;

void sithFasterMoves_LoadConfig(void)
{
#if SITHFASTERMOVES_SUPPORTED
    sithFasterMoves_bEnabled = stdConfig_HasStarted()
        ? stdConfig_GetBool(SITHFASTERMOVES_CFG_GAMEPLAY_FASTERMOVES, true) != 0
        : 1;
#else
    sithFasterMoves_bEnabled = 0;
#endif
}

int sithFasterMoves_IsEnabled(void)
{
    return sithFasterMoves_bEnabled;
}

void J3DAPI sithFasterMoves_SetEnabled(int bEnabled)
{
#if SITHFASTERMOVES_SUPPORTED
    const int bNewValue = bEnabled != 0;
    if ( bNewValue == sithFasterMoves_bEnabled )
    {
        return;
    }

    sithFasterMoves_bEnabled = bNewValue;
    if ( stdConfig_HasStarted() )
    {
        (void)stdConfig_SetBool(SITHFASTERMOVES_CFG_GAMEPLAY_FASTERMOVES, bNewValue);
    }
#else
    J3D_UNUSED(bEnabled);
    sithFasterMoves_bEnabled = 0;
#endif
}
