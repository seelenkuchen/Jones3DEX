// The vignette and film-grain options of the Babylon render adapter. The Babylon postfx effects draw
// them, in the output chain (stdRenderBabylonOutput.cpp).
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include <std/General/std.h>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"

using namespace stdRenderBabylonInternal;

bool stdRenderBabylon_SetVignette(bool bEnabled)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetVignette: not open.\n");
        return false;
    }

    stdRenderBabylon_state.bVignette     = bEnabled;
    stdRenderBabylon_state.bFxSetupFailed = false;
    return true;
}

bool stdRenderBabylon_GetVignette()
{
    return stdRenderBabylon_state.bVignette;
}

bool stdRenderBabylon_SetFilmGrain(bool bEnabled)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetFilmGrain: not open.\n");
        return false;
    }

    stdRenderBabylon_state.bFilmGrain    = bEnabled;
    stdRenderBabylon_state.bFxSetupFailed = false;
    return true;
}

bool stdRenderBabylon_GetFilmGrain()
{
    return stdRenderBabylon_state.bFilmGrain;
}
