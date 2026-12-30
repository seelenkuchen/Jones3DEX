// Added: the Health key's keyboard mute; see JonesHealthKeyMute.h.
#include "JonesHealthKeyMute.h"

#include <sith/Devices/sithControl.h>

void JonesHealthKeyMute_Reset(JonesHealthKeyMute* pState)
{
    if ( pState )
    {
        pState->bMuted      = false;
        pState->bWasKeyHeld = false;
    }

    sithControl_SetDeviceKeyMuted(SITHCONTROL_HEALTH, SITHCONTROL_DEVICE_KEYBOARD, false);
}

bool JonesHealthKeyMute_Update(JonesHealthKeyMute* pState, bool bHealthKeyPartActive,
    bool bBaseAllowed, bool bKeyHeld)
{
    if ( !pState )
    {
        return false;
    }

    if ( bHealthKeyPartActive && bBaseAllowed )
    {
        pState->bMuted = true;
    }
    else if ( pState->bMuted && pState->bWasKeyHeld && bKeyHeld )
    {
        // Added: the mute ended while the key was held; it stays muted until it is released.
        pState->bMuted = true;
    }
    else
    {
        pState->bMuted = false;
    }

    sithControl_SetDeviceKeyMuted(SITHCONTROL_HEALTH, SITHCONTROL_DEVICE_KEYBOARD,
        pState->bMuted);
    pState->bWasKeyHeld = bKeyHeld;
    return pState->bMuted;
}
