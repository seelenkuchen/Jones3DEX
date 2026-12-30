// Added: the weapon wheel's pure state machine; see JonesWeaponWheel.h. It holds no game state
// and reads the clock only from the input struct, so the tests drive every boundary directly.
#include "JonesWeaponWheel.h"

#include <Jones3D/Display/JonesWheelPointing.h>

#include <math.h>
#include <stddef.h>
#include <string.h>

static JonesWeaponWheelState JonesWeaponWheel_state = { false, 0u, -1, false, { { 0 } } };
static bool     JonesWeaponWheel_bAwaitRelease = true;
static bool     JonesWeaponWheel_bPressActive;
static uint32_t JonesWeaponWheel_msecPressed;
static bool     JonesWeaponWheel_bHaveLastNow;
static uint32_t JonesWeaponWheel_msecLastNow;
// Added: the shared stick pointing state and the previous frame's other-page flag.
static JonesWheelPointing JonesWeaponWheel_pointing;
static bool               JonesWeaponWheel_bOtherPage;

static void JonesWeaponWheel_SyncPointing(void)
{
    JonesWeaponWheel_state.pointedPlace = JonesWeaponWheel_pointing.pointedPlace;
    JonesWeaponWheel_state.bHasPointed  = JonesWeaponWheel_pointing.bHasPointed;
}

static void JonesWeaponWheel_ClearPointing(void)
{
    JonesWheelPointing_Begin(&JonesWeaponWheel_pointing, 0.0f, 0.0f, -1);
    JonesWeaponWheel_SyncPointing();
}

static void JonesWeaponWheel_Close(void)
{
    JonesWeaponWheel_state.bOpen         = false;
    JonesWeaponWheel_state.msecOpenSince = 0u;
    JonesWeaponWheel_ClearPointing();
    JonesWeaponWheel_bOtherPage          = false;
}

static int JonesWeaponWheel_FindPlaceForWeapon(const JonesWeaponWheelInput* pInput)
{
    if ( !pInput || pInput->weaponInHand == SITHWEAPON_NO_WEAPON )
    {
        return -1;
    }

    for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
    {
        if ( pInput->aPlaces[i].weaponId == pInput->weaponInHand )
        {
            return i;
        }
    }

    return -1;
}

static void JonesWeaponWheel_BeginPointing(const JonesWeaponWheelInput* pInput)
{
    JonesWheelPointing_Begin(&JonesWeaponWheel_pointing, pInput->stickX, pInput->stickY,
        JonesWeaponWheel_FindPlaceForWeapon(pInput));
    JonesWeaponWheel_SyncPointing();
}

static void JonesWeaponWheel_UpdatePointing(const JonesWeaponWheelInput* pInput)
{
    JonesWheelPointing_Update(&JonesWeaponWheel_pointing, pInput->stickX, pInput->stickY,
        JONESWEAPONWHEEL_NUMPLACES);
    JonesWeaponWheel_SyncPointing();
}

void JonesWeaponWheel_Reset(void)
{
    memset(&JonesWeaponWheel_state, 0, sizeof(JonesWeaponWheel_state));
    JonesWeaponWheel_state.pointedPlace = -1;
    JonesWeaponWheel_bAwaitRelease      = true;
    JonesWeaponWheel_bPressActive       = false;
    JonesWeaponWheel_msecPressed        = 0u;
    JonesWeaponWheel_bHaveLastNow       = false;
    JonesWeaponWheel_msecLastNow        = 0u;
    JonesWeaponWheel_ClearPointing();
    JonesWeaponWheel_bOtherPage         = false;
}

JonesWeaponWheelResult JonesWeaponWheel_Update(const JonesWeaponWheelInput* pInput,
    JonesWeaponWheelOutput* pOutput)
{
    if ( pOutput )
    {
        pOutput->result   = JONESWEAPONWHEEL_RESULT_NONE;
        pOutput->weaponId = SITHWEAPON_NO_WEAPON;
    }

    if ( !pInput )
    {
        return JONESWEAPONWHEEL_RESULT_NONE;
    }

    for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
    {
        JonesWeaponWheel_state.aPlaces[i] = pInput->aPlaces[i];
    }

    // Added: a clock that goes backwards is a clock reset or jump. Close without picking and
    // drop this frame so nothing opens or picks on it.
    if ( JonesWeaponWheel_bHaveLastNow
        && (int32_t)(pInput->msecNow - JonesWeaponWheel_msecLastNow) < 0 )
    {
        JonesWeaponWheel_Close();
        JonesWeaponWheel_bPressActive = false;
        JonesWeaponWheel_bAwaitRelease = pInput->bButtonHeld;
        JonesWeaponWheel_msecLastNow   = pInput->msecNow;
        return JONESWEAPONWHEEL_RESULT_NONE;
    }

    JonesWeaponWheel_bHaveLastNow = true;
    JonesWeaponWheel_msecLastNow  = pInput->msecNow;

    if ( JonesWeaponWheel_bAwaitRelease )
    {
        if ( pInput->bButtonHeld )
        {
            JonesWeaponWheel_Close();
            JonesWeaponWheel_bPressActive = false;
            return JONESWEAPONWHEEL_RESULT_NONE;
        }

        JonesWeaponWheel_bAwaitRelease = false;
    }

    if ( !pInput->bAllowed || !pInput->bFocused )
    {
        // Added: not allowed or focus lost closes without a pick and stays shut until the button
        // has been released once. A press that begins here does nothing, also on release.
        JonesWeaponWheel_Close();
        JonesWeaponWheel_bPressActive = false;
        if ( pInput->bButtonHeld )
        {
            JonesWeaponWheel_bAwaitRelease = true;
        }
        return JONESWEAPONWHEEL_RESULT_NONE;
    }

    if ( !pInput->bButtonHeld )
    {
        if ( !JonesWeaponWheel_bPressActive )
        {
            JonesWeaponWheel_Close();
            return JONESWEAPONWHEEL_RESULT_NONE;
        }

        JonesWeaponWheel_bPressActive = false;
        JonesWeaponWheelResult result = JONESWEAPONWHEEL_RESULT_NONE;
        SithWeaponId weaponId         = SITHWEAPON_NO_WEAPON;

        if ( pInput->bOtherPage )
        {
            // Added: a normal release on another page never selects a weapon or toggles.
            result = JONESWEAPONWHEEL_RESULT_OTHERPAGE;
        }
        else if ( JonesWeaponWheel_state.bOpen )
        {
            const int place = JonesWeaponWheel_state.pointedPlace;
            if ( JonesWeaponWheel_state.bHasPointed
                && place >= 0
                && place < JONESWEAPONWHEEL_NUMPLACES )
            {
                const JonesWeaponWheelPlace* pPlace = &pInput->aPlaces[place];
                if ( pPlace->weaponId != SITHWEAPON_NO_WEAPON
                    && pPlace->bOwned
                    && pPlace->bAvailable
                    && pPlace->weaponId != pInput->weaponInHand )
                {
                    result   = JONESWEAPONWHEEL_RESULT_SELECT;
                    weaponId = pPlace->weaponId;
                }
            }
        }
        else
        {
            const int32_t elapsed = (int32_t)(pInput->msecNow - JonesWeaponWheel_msecPressed);
            // Added: the Health key's unopened release is a tap however long the slow frame was.
            if ( elapsed >= 0
                && ((uint32_t)elapsed < JONESWEAPONWHEEL_HOLD_MS
                    || pInput->bUnopenedReleaseIsTap) )
            {
                result = JONESWEAPONWHEEL_RESULT_TOGGLE;
            }
        }

        JonesWeaponWheel_Close();
        if ( pOutput )
        {
            pOutput->result   = result;
            pOutput->weaponId = weaponId;
        }
        return result;
    }

    if ( !JonesWeaponWheel_bPressActive )
    {
        JonesWeaponWheel_bPressActive = true;
        JonesWeaponWheel_msecPressed  = pInput->msecNow;
        JonesWeaponWheel_Close();
    }

    if ( !JonesWeaponWheel_state.bOpen )
    {
        const int32_t elapsed = (int32_t)(pInput->msecNow - JonesWeaponWheel_msecPressed);
        if ( elapsed < (int32_t)JONESWEAPONWHEEL_HOLD_MS )
        {
            return JONESWEAPONWHEEL_RESULT_NONE;
        }

        JonesWeaponWheel_state.bOpen         = true;
        JonesWeaponWheel_state.msecOpenSince = pInput->msecNow;
        JonesWeaponWheel_BeginPointing(pInput);

        if ( pInput->bOtherPage )
        {
            // Added: another page is shown, so no weapon place is pointed at.
            JonesWeaponWheel_ClearPointing();
            JonesWeaponWheel_bOtherPage = true;
            return JONESWEAPONWHEEL_RESULT_NONE;
        }

        JonesWeaponWheel_bOtherPage = false;
        JonesWeaponWheel_UpdatePointing(pInput);
        return JONESWEAPONWHEEL_RESULT_NONE;
    }

    if ( pInput->bOtherPage )
    {
        // Added: the weapon page is hidden behind another page; keep it unpointed and do not
        // point at anything until that page closes.
        JonesWeaponWheel_ClearPointing();
        JonesWeaponWheel_bOtherPage = true;
        return JONESWEAPONWHEEL_RESULT_NONE;
    }

    if ( JonesWeaponWheel_bOtherPage )
    {
        // Added: returning from another page starts pointing again exactly like at opening.
        JonesWeaponWheel_bOtherPage = false;
        JonesWeaponWheel_BeginPointing(pInput);
        JonesWeaponWheel_UpdatePointing(pInput);
        return JONESWEAPONWHEEL_RESULT_NONE;
    }

    JonesWeaponWheel_UpdatePointing(pInput);
    return JONESWEAPONWHEEL_RESULT_NONE;
}

const JonesWeaponWheelState* JonesWeaponWheel_GetState(void)
{
    return &JonesWeaponWheel_state;
}

bool JonesWeaponWheel_IsOpen(void)
{
    return JonesWeaponWheel_state.bOpen;
}
