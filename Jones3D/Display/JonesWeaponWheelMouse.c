// Added: the mouse page switch and right button rules beside the keyboard weapon wheel; see
// JonesWeaponWheelMouse.h.
#include "JonesWeaponWheelMouse.h"

#include <sith/Devices/sithControl.h>

void JonesWeaponWheelMouse_Reset(JonesWeaponWheelMouse* pState)
{
    if ( pState )
    {
        pState->bHavePageSwitch      = false;
        pState->msecLastPageSwitch   = 0u;
        pState->bWasButtonHeld       = true;
        pState->bWasWheelOpen        = false;
        pState->bAwaitInitialRelease = false;
        pState->bTargetLockMuted     = false;
    }

    sithControl_SetDeviceKeyMuted(SITHCONTROL_TARGETLOCK, SITHCONTROL_DEVICE_MOUSE, false);
}

bool JonesWeaponWheelMouse_UpdatePage(JonesWeaponWheelMouse* pState, uint32_t msecNow,
    JonesWeaponWheelDevice owner, bool bPadActive, bool bKeyActive, bool bHealthActive,
    bool bOwnerHeld, bool bOwnerDisconnected, bool bWasOpen, bool bPageWasShown,
    int pageSteps, JonesWeaponWheelPageState* pOut)
{
    if ( pOut )
    {
        pOut->bOtherPage = bPadActive && bPageWasShown;
        pOut->bShowPage  = false;
        pOut->bBackPage  = false;
    }
    if ( !pState )
    {
        return false;
    }

    const bool bKeyboardOwner = JonesWeaponWheelOwner_IsKeyboardKey(owner);
    bool bToggle = false;
    if ( bWasOpen && bKeyboardOwner && bOwnerHeld && !bOwnerDisconnected
        && pageSteps != 0
        && (!pState->bHavePageSwitch
            || (uint32_t)(msecNow - pState->msecLastPageSwitch)
                >= JONESWEAPONWHEELMOUSE_PAGE_LOCK_MS) )
    {
        pState->bHavePageSwitch    = true;
        pState->msecLastPageSwitch = msecNow;
        bToggle = true;
    }

    const bool bQKeyActive = owner == JONESWEAPONWHEELDEVICE_KEYBOARD && bKeyActive;
    const bool bHealthKeyActive = owner == JONESWEAPONWHEELDEVICE_HEALTHKEY
        && bHealthActive;
    bool bOtherPage = bPadActive && bPageWasShown;
    if ( bQKeyActive && !bOwnerDisconnected )
    {
        bOtherPage = bWasOpen ? bPageWasShown : false;
    }
    else if ( bHealthKeyActive && !bOwnerDisconnected )
    {
        // Added: the Health key opens on the healing page, but a tap released before opening
        // must stay on the weapon side so the release is read as a tap, not OTHERPAGE.
        bOtherPage = bWasOpen ? bPageWasShown : bOwnerHeld;
    }
    if ( bToggle )
    {
        bOtherPage = !bOtherPage;
    }

    if ( pOut )
    {
        pOut->bOtherPage = bOtherPage;
        if ( bKeyboardOwner && !bOwnerDisconnected )
        {
            pOut->bShowPage = bOtherPage && !bPageWasShown;
            pOut->bBackPage = !bOtherPage && bPageWasShown;
        }
    }

    return bToggle;
}

bool JonesWeaponWheelMouse_UpdateButton(JonesWeaponWheelMouse* pState,
    bool bKeyboardWheelOpen, bool bHealingPage, bool bButtonHeld)
{
    if ( !pState )
    {
        return false;
    }

    const bool bNewPress = bButtonHeld && !pState->bWasButtonHeld;
    bool bSetPressed = false;

    if ( bKeyboardWheelOpen )
    {
        if ( !pState->bWasWheelOpen )
        {
            pState->bWasWheelOpen = true;
            if ( bButtonHeld )
            {
                // Added: a button already held when the wheel opened keeps the running target
                // lock; it is muted only after it was released once.
                pState->bAwaitInitialRelease = true;
            }
            else
            {
                pState->bAwaitInitialRelease = false;
                pState->bTargetLockMuted     = true;
            }
        }

        if ( pState->bAwaitInitialRelease )
        {
            if ( !bButtonHeld )
            {
                pState->bAwaitInitialRelease = false;
                pState->bTargetLockMuted     = true;
            }
        }
        else
        {
            pState->bTargetLockMuted = true;
        }

        if ( bNewPress && bHealingPage )
        {
            bSetPressed = true;
        }
    }
    else
    {
        pState->bWasWheelOpen        = false;
        pState->bAwaitInitialRelease = false;
        // Added: the mute outlives the closing wheel until the button is released once.
        if ( pState->bTargetLockMuted && !bButtonHeld )
        {
            pState->bTargetLockMuted = false;
        }
    }

    sithControl_SetDeviceKeyMuted(SITHCONTROL_TARGETLOCK, SITHCONTROL_DEVICE_MOUSE,
        pState->bTargetLockMuted);
    pState->bWasButtonHeld = bButtonHeld;
    return bSetPressed;
}
