// Added: the weapon wheel's one-device ownership rule; see JonesWeaponWheelOwner.h.
#include "JonesWeaponWheelOwner.h"

bool JonesWeaponWheelOwner_IsKeyboardKey(JonesWeaponWheelDevice device)
{
    return device == JONESWEAPONWHEELDEVICE_KEYBOARD
        || device == JONESWEAPONWHEELDEVICE_HEALTHKEY;
}

void JonesWeaponWheelOwner_Resolve(JonesWeaponWheelDevice owner,
    bool bPadActive, bool bKeyActive, bool bHealthActive,
    bool bPadHeld, bool bKeyHeld, bool bHealthHeld,
    JonesWeaponWheelOwnerFlags* pFlags)
{
    if ( !pFlags )
    {
        return;
    }

    pFlags->bPadActive = owner == JONESWEAPONWHEELDEVICE_PAD && bPadActive;
    pFlags->bKeyActive = owner == JONESWEAPONWHEELDEVICE_KEYBOARD && bKeyActive;
    pFlags->bHealthKeyActive = owner == JONESWEAPONWHEELDEVICE_HEALTHKEY
        && bHealthActive;
    pFlags->bKeyboardKeyActive = JonesWeaponWheelOwner_IsKeyboardKey(owner)
        && (owner == JONESWEAPONWHEELDEVICE_HEALTHKEY ? bHealthActive : bKeyActive);
    pFlags->bHeld = owner == JONESWEAPONWHEELDEVICE_PAD
        ? (bPadActive && bPadHeld)
        : owner == JONESWEAPONWHEELDEVICE_KEYBOARD
            ? (bKeyActive && bKeyHeld)
            : owner == JONESWEAPONWHEELDEVICE_HEALTHKEY
                ? (bHealthActive && bHealthHeld)
                : false;
}

void JonesWeaponWheelOwner_Reset(JonesWeaponWheelOwnerState* pState)
{
    if ( !pState )
    {
        return;
    }

    pState->owner               = JONESWEAPONWHEELDEVICE_NONE;
    pState->bPadWasHeld         = false;
    pState->bKeyWasHeld         = false;
    pState->bHealthKeyWasHeld   = false;
}

JonesWeaponWheelDevice JonesWeaponWheelOwner_Update(JonesWeaponWheelOwnerState* pState,
    bool bPadActive, bool bKeyActive, bool bHealthActive,
    bool bPadHeld, bool bKeyHeld, bool bHealthHeld, bool* pbDisconnected)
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
    const bool bHealthPressed = bHealthActive && bHealthHeld
        && !pState->bHealthKeyWasHeld;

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
        else if ( bHealthPressed )
        {
            owner = JONESWEAPONWHEELDEVICE_HEALTHKEY;
        }
        pState->owner = owner;
    }
    else if ( owner == JONESWEAPONWHEELDEVICE_PAD && !bPadActive )
    {
        bDisconnected = true;
    }
    else if ( JonesWeaponWheelOwner_IsKeyboardKey(owner)
        && !(owner == JONESWEAPONWHEELDEVICE_HEALTHKEY ? bHealthActive : bKeyActive) )
    {
        bDisconnected = true;
    }

    JonesWeaponWheelOwnerFlags flags;
    JonesWeaponWheelOwner_Resolve(owner, bPadActive, bKeyActive, bHealthActive,
        bPadHeld, bKeyHeld, bHealthHeld, &flags);
    const bool bOwnerHeld = flags.bHeld;

    if ( owner != JONESWEAPONWHEELDEVICE_NONE && (bDisconnected || !bOwnerHeld) )
    {
        pState->owner = JONESWEAPONWHEELDEVICE_NONE;
    }

    pState->bPadWasHeld       = bPadHeld;
    pState->bKeyWasHeld       = bKeyHeld;
    pState->bHealthKeyWasHeld = bHealthHeld;

    if ( pbDisconnected )
    {
        *pbDisconnected = bDisconnected;
    }

    return owner;
}
