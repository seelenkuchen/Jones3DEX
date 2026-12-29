// Added: the Babylon column's adapter context store: the one file-static pointer the adapter edge
// shares between the composition root and the backend files. No other state.
#include "stdBabylon.h"

#include <babylon/render/Device.h>

#include <cstdio>
#include <cstdlib>

static StdBabylonContext* stdBabylon_pContext = nullptr;
static bool stdBabylon_bVirtualClockActive = false;

void stdBabylon_SetContext(StdBabylonContext* pContext)
{
    stdBabylon_pContext = pContext;
}

StdBabylonContext* stdBabylon_GetContext()
{
    return stdBabylon_pContext;
}

StdBabylonContext& stdBabylon_RequireContext(const char* pFunction)
{
    if ( !stdBabylon_pContext )
    {
        fprintf(stderr, "ERROR: %s: no Babylon platform context installed!\n", pFunction);
        abort();
    }

    return *stdBabylon_pContext;
}

bool stdBabylon_IsRenderDeviceLost()
{
    return stdBabylon_pContext && stdBabylon_pContext->pRenderDevice
        && stdBabylon_pContext->pRenderDevice->isLost();
}

bool stdBabylon_VirtualClockActive()
{
    return stdBabylon_bVirtualClockActive;
}

void stdBabylon_SetVirtualClockActive(bool bActive)
{
    stdBabylon_bVirtualClockActive = bActive;
}
