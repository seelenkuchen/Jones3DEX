// Added: the weapon wheel's one-device ownership rule; see JonesWeaponWheelOwner.h.
#include "JonesWeaponWheelOwner.h"

void JonesWeaponWheelOwner_Reset(JonesWeaponWheelOwnerState* pState)
{
    if ( !pState )
    {
        return;
    }

    pState->owner      = JONESWEAPONWHEELDEVICE_NONE;
    pState->bPadWasHeld = false;
    pState->bKeyWasHeld = false;
}

JonesWeaponWheelDevice JonesWeaponWheelOwner_Update(JonesWeaponWheelOwnerState* pState,
    bool bPadActive, bool bKeyActive, bool bPadHeld, bool bKeyHeld, bool* pbDisconnected)
{
    if ( pbDisconnected )
    {
        *pbDisconnected = false;
    }

    if ( !pState )
    {
        return JONESWEAPONWHEELDEVICE_NONE;
    }

    const bool bPadPressed = bPadActive && bPadHeld && !pState->bPadWasHeld;
    const bool bKeyPressed = bKeyActive && bKeyHeld && !pState->bKeyWasHeld;

    JonesWeaponWheelDevice owner = pState->owner;
    bool bDisconnected = false;
    if ( owner == JONESWEAPONWHEELDEVICE_NONE )
    {
        if ( bPadPressed )
        {
            owner = JONESWEAPONWHEELDEVICE_PAD;
        }
        else if ( bKeyPressed )
        {
            owner = JONESWEAPONWHEELDEVICE_KEYBOARD;
        }
        pState->owner = owner;
    }
    else if ( owner == JONESWEAPONWHEELDEVICE_PAD && !bPadActive )
    {
        bDisconnected = true;
    }
    else if ( owner == JONESWEAPONWHEELDEVICE_KEYBOARD && !bKeyActive )
    {
        bDisconnected = true;
    }

    bool bOwnerHeld = false;
    if ( owner == JONESWEAPONWHEELDEVICE_PAD )
    {
        bOwnerHeld = bPadActive && bPadHeld;
    }
    else if ( owner == JONESWEAPONWHEELDEVICE_KEYBOARD )
    {
        bOwnerHeld = bKeyActive && bKeyHeld;
    }

    if ( owner != JONESWEAPONWHEELDEVICE_NONE && (bDisconnected || !bOwnerHeld) )
    {
        pState->owner = JONESWEAPONWHEELDEVICE_NONE;
    }

    pState->bPadWasHeld = bPadHeld;
    pState->bKeyWasHeld = bKeyHeld;

    if ( pbDisconnected )
    {
        *pbDisconnected = bDisconnected;
    }

    return owner;
}
