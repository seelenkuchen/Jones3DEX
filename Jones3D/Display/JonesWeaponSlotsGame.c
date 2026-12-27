// Added: the assigned weapon slots' game connection; see JonesWeaponSlotsGame.h. One rendered
// frame reads the two pad controls, mutes their old previous/next meaning while active, assigns
// the marked wheel place while the wheel is open and, while it is closed, draws the assigned
// weapon or puts it away when it is already in hand. Safe with no player, no inventory, during
// level changes, cutscenes and death.
#include "JonesWeaponSlotsGame.h"

#include <Jones3D/Display/JonesHealthChoiceGame.h> // Added: the healing page leaves the slots alone
#include <Jones3D/Display/JonesWeaponPendingKey.h>
#include <Jones3D/Display/JonesWeaponWheel.h>
#include <Jones3D/Display/JonesWeaponWheelAllowed.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithWeaponSlots.h>
#include <sith/World/sithWeapon.h>

#include <string.h>

static bool JonesWeaponSlotsGame_bLeftWasHeld;
static bool JonesWeaponSlotsGame_bRightWasHeld;
static bool JonesWeaponSlotsGame_bLeftAwaitRelease;
static bool JonesWeaponSlotsGame_bRightAwaitRelease;
static bool JonesWeaponSlotsGame_bMuted;

bool JonesWeaponSlotsGame_IsActive(void)
{
    return JonesWeaponWheelGame_IsPadActive(); // Added: the D-pad slots belong to the pad part
}

void JonesWeaponSlotsGame_Reset(void)
{
    // A button already held when the state resets must be released once before it acts again.
    JonesWeaponSlotsGame_bLeftWasHeld      = true;
    JonesWeaponSlotsGame_bRightWasHeld     = true;
    JonesWeaponSlotsGame_bLeftAwaitRelease = false;
    JonesWeaponSlotsGame_bRightAwaitRelease = false;
    if ( JonesWeaponSlotsGame_bMuted )
    {
        sithControl_SetGamepadKeyMuted(SITHCONTROL_PREVWEAPON, false);
        sithControl_SetGamepadKeyMuted(SITHCONTROL_NEXTWEAPON, false);
        JonesWeaponSlotsGame_bMuted = false;
    }
    JonesWeaponPendingKey_Clear();
}

static void JonesWeaponSlotsGame_AssignMarkedPlace(SithWeaponSlot slot)
{
    const JonesWeaponWheelState* pWheel = JonesWeaponWheelGame_GetState();
    const JonesWeaponWheelSnapshot* pSnapshot = JonesWeaponWheelGame_GetSnapshot();
    if ( !pWheel || !pWheel->bOpen || !pSnapshot || !pSnapshot->bValid )
    {
        return;
    }

    const int place = pWheel->pointedPlace;
    if ( place < 0 || place >= JONESWEAPONWHEEL_NUMPLACES
        || !pSnapshot->aPlaces[place].bFound )
    {
        return;
    }

    const SithWeaponId weaponId = JonesWeaponWheelGame_GetPlaceWeapon(place);
    if ( !sithWeaponSlots_IsValidWeapon(weaponId) )
    {
        return;
    }

    sithWeaponSlots_Assign(slot, weaponId);
}

static void JonesWeaponSlotsGame_UseSlot(SithWeaponSlot slot, SithThing* pThing,
    bool bWeaponsUsable)
{
    if ( !pThing )
    {
        return;
    }

    const SithWeaponId weaponId = sithWeaponSlots_Get(slot);
    if ( !sithWeaponSlots_IsValidWeapon(weaponId) )
    {
        return;
    }

    if ( sithInventory_GetInventory(pThing, weaponId) == 0.0f
        || !sithInventory_IsInventoryAvailable(pThing, weaponId) )
    {
        return;
    }

    if ( sithQuickSelect_GetWeaponInHand(pThing) == weaponId )
    {
        JonesWeaponPendingKey_Submit(SITHCONTROL_WEAPONTOGGLE, bWeaponsUsable);
        return;
    }

    const SithControlFunction keyId = sithWeapon_GetControlKeyForWeapon(weaponId);
    if ( (int)keyId < 0 )
    {
        return;
    }

    JonesWeaponPendingKey_Submit(keyId, bWeaponsUsable);
}

void JonesWeaponSlotsGame_UpdateFrame(void)
{
    if ( !JonesWeaponSlotsGame_IsActive() )
    {
        JonesWeaponSlotsGame_Reset();
        return;
    }

    sithControl_SetGamepadKeyMuted(SITHCONTROL_PREVWEAPON, true);
    sithControl_SetGamepadKeyMuted(SITHCONTROL_NEXTWEAPON, true);
    JonesWeaponSlotsGame_bMuted = true;

    JonesWeaponSlotsInput input;
    memset(&input, 0, sizeof(input));
    JonesWeaponSlotsInput_Read(&input);

    SithThing* pPlayerThing = JonesWeaponWheelAllowed_LivePlayer();
    const bool bBaseAllowed = JonesWeaponWheelAllowed_IsBaseAllowed(pPlayerThing);
    const bool bFocused    = input.bFocused;
    const bool bWeaponsUsable = pPlayerThing
        ? (sithWeapon_IsLocalPlayerUnableToUseWeapon() == 0)
        : false;
    const JonesWeaponWheelState* pWheel = JonesWeaponWheelGame_GetState();
    const bool bWheelOpen = pWheel && pWheel->bOpen;

    const bool bLeftEdge  = input.bLeftHeld && !JonesWeaponSlotsGame_bLeftWasHeld;
    const bool bRightEdge = input.bRightHeld && !JonesWeaponSlotsGame_bRightWasHeld;

    if ( !input.bLeftHeld )
    {
        JonesWeaponSlotsGame_bLeftAwaitRelease = false;
    }
    if ( !input.bRightHeld )
    {
        JonesWeaponSlotsGame_bRightAwaitRelease = false;
    }

    if ( bWheelOpen )
    {
        // A press held while the wheel is open must be released and pressed again before it can
        // draw a weapon after closing.
        if ( input.bLeftHeld )
        {
            JonesWeaponSlotsGame_bLeftAwaitRelease = true;
        }
        if ( input.bRightHeld )
        {
            JonesWeaponSlotsGame_bRightAwaitRelease = true;
        }

        if ( bBaseAllowed && bFocused && !JonesHealthChoiceGame_IsPageShown() )
        {
            // Added: on the healing page the left and right buttons assign nothing.
            if ( bLeftEdge )
            {
                JonesWeaponSlotsGame_AssignMarkedPlace(SITHWEAPONSLOT_LEFT);
            }
            if ( bRightEdge )
            {
                JonesWeaponSlotsGame_AssignMarkedPlace(SITHWEAPONSLOT_RIGHT);
            }
        }
    }
    else
    {
        // Process a waiting pick before a new press so a new pick replaces it.
        JonesWeaponPendingKey_Update(bBaseAllowed, bFocused, bWeaponsUsable);

        if ( bBaseAllowed && bFocused )
        {
            if ( bLeftEdge && !JonesWeaponSlotsGame_bLeftAwaitRelease )
            {
                JonesWeaponSlotsGame_UseSlot(SITHWEAPONSLOT_LEFT, pPlayerThing,
                    bWeaponsUsable);
            }
            if ( bRightEdge && !JonesWeaponSlotsGame_bRightAwaitRelease )
            {
                JonesWeaponSlotsGame_UseSlot(SITHWEAPONSLOT_RIGHT, pPlayerThing,
                    bWeaponsUsable);
            }
        }
    }

    JonesWeaponSlotsGame_bLeftWasHeld  = input.bLeftHeld;
    JonesWeaponSlotsGame_bRightWasHeld = input.bRightHeld;
}
