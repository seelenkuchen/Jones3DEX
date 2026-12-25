// Added: the weapon wheel's pure state machine; see JonesWeaponWheel.h. It holds no game state
// and reads the clock only from the input struct, so the tests drive every boundary directly.
#include "JonesWeaponWheel.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#define JONESWEAPONWHEEL_RADTODEG 57.29577951308232f

static JonesWeaponWheelState JonesWeaponWheel_state = { false, 0u, -1, false, { { 0 } } };
static bool     JonesWeaponWheel_bAwaitRelease = true;
static bool     JonesWeaponWheel_bPressActive;
static uint32_t JonesWeaponWheel_msecPressed;
static bool     JonesWeaponWheel_bHaveLastNow;
static uint32_t JonesWeaponWheel_msecLastNow;

static void JonesWeaponWheel_Close(void)
{
    JonesWeaponWheel_state.bOpen         = false;
    JonesWeaponWheel_state.msecOpenSince = 0u;
    JonesWeaponWheel_state.pointedPlace  = -1;
    JonesWeaponWheel_state.bHasPointed   = false;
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

static void JonesWeaponWheel_UpdatePointing(const JonesWeaponWheelInput* pInput)
{
    const float x = pInput->stickX;
    const float y = pInput->stickY;
    const float length = sqrtf(x * x + y * y);
    if ( !(length >= JONESWEAPONWHEEL_POINT_THRESHOLD) )
    {
        // Added: centre keeps the last place, and NaN counts as centre too.
        return;
    }

    float angle = atan2f(x, y) * JONESWEAPONWHEEL_RADTODEG; // top 0, clockwise positive
    if ( angle < 0.0f )
    {
        angle += 360.0f;
    }

    int candidate = (int)lroundf(angle / 30.0f) % JONESWEAPONWHEEL_NUMPLACES;
    if ( candidate < 0 )
    {
        candidate += JONESWEAPONWHEEL_NUMPLACES;
    }

    if ( JonesWeaponWheel_state.bHasPointed
        && JonesWeaponWheel_state.pointedPlace >= 0
        && JonesWeaponWheel_state.pointedPlace < JONESWEAPONWHEEL_NUMPLACES )
    {
        const float center = (float)JonesWeaponWheel_state.pointedPlace * 30.0f;
        float diff = angle - center;
        while ( diff > 180.0f )
        {
            diff -= 360.0f;
        }
        while ( diff < -180.0f )
        {
            diff += 360.0f;
        }

        // Added: the current place keeps a 3 degree hold past its border so a stick on the edge
        // does not flicker between two neighbours.
        if ( fabsf(diff) <= 15.0f + JONESWEAPONWHEEL_BORDER_HOLD_DEGREES )
        {
            return;
        }
    }

    JonesWeaponWheel_state.pointedPlace = candidate;
    JonesWeaponWheel_state.bHasPointed  = true;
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

        if ( JonesWeaponWheel_state.bOpen )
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
            if ( elapsed >= 0 && (uint32_t)elapsed < JONESWEAPONWHEEL_HOLD_MS )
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
        JonesWeaponWheel_state.bHasPointed   = false;
        JonesWeaponWheel_state.pointedPlace  = JonesWeaponWheel_FindPlaceForWeapon(pInput);
    }

    // Added: the opening frame also starts pointing if the stick is already deflected.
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
