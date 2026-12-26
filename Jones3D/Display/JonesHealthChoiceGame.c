// Added: the healing item choice's game connection; see JonesHealthChoiceGame.h. One rendered
// frame sets the choice active with the assigned slots, mutes the pad's health binding while a
// pad-opened wheel is open and steps the choice on each new press. Once muted, the binding stays
// muted until the button reads released once, also in refused states; only reset and inactive
// frames unmute while it is held. Safe with no player, during level changes, cutscenes, death
// and focus loss.
#include "JonesHealthChoiceGame.h"

#include <Jones3D/Display/JonesWeaponSlotsGame.h>
#include <Jones3D/Display/JonesWeaponWheel.h>
#include <Jones3D/Display/JonesWeaponWheelAllowed.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithQuickSelect.h>

#include <string.h>

static bool JonesHealthChoiceGame_bWasHeld;
static bool JonesHealthChoiceGame_bMuted;

static void JonesHealthChoiceGame_Unmute(void)
{
    if ( JonesHealthChoiceGame_bMuted )
    {
        sithControl_SetGamepadKeyMuted(SITHCONTROL_HEALTH, false);
        JonesHealthChoiceGame_bMuted = false;
    }
}

void JonesHealthChoiceGame_Reset(void)
{
    // A button already held when the state resets must be released once before it acts again.
    JonesHealthChoiceGame_bWasHeld = true;
    JonesHealthChoiceGame_Unmute();
    sithHealthChoice_SetActive(false);
}

static void JonesHealthChoiceGame_Step(SithThing* pThing)
{
    bool abOwned[SITHHEALTHCHOICE_NUMITEMS];
    for ( size_t i = 0u; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
    {
        abOwned[i] = sithQuickSelect_CarriesHealthItem(pThing,
            sithHealthChoice_aItems[i]);
    }
    sithHealthChoice_Step(abOwned);
}

void JonesHealthChoiceGame_UpdateFrame(void)
{
#ifdef J3D_QOL_IMPROVEMENTS
    const bool bActive = JonesWeaponSlotsGame_IsActive();
#else
    const bool bActive = false; // Added: the choice is locked off without the QOL improvements
#endif
    if ( !bActive )
    {
        JonesHealthChoiceGame_Reset();
        return;
    }

    sithHealthChoice_SetActive(true);

    JonesWeaponSlotsInput input;
    memset(&input, 0, sizeof(input));
    JonesWeaponSlotsInput_Read(&input);

    SithThing* pPlayerThing = JonesWeaponWheelAllowed_LivePlayer();
    const bool bAllowed = pPlayerThing
        && JonesWeaponWheelAllowed_IsBaseAllowed(pPlayerThing)
        && input.bFocused;
    const JonesWeaponWheelState* pWheel = JonesWeaponWheelGame_GetState();
    const bool bWheelOpen = pWheel && pWheel->bOpen;
    const bool bPadOpened = bWheelOpen && JonesWeaponWheelGame_IsOpenedByPad();

    if ( !bAllowed )
    {
        // Refused states (death, cutscene, focus loss) never step; a mute still waits for the
        // button to read released once so the held press cannot heal when input returns.
        if ( JonesHealthChoiceGame_bMuted && !input.bHealthHeld )
        {
            JonesHealthChoiceGame_Unmute();
        }
    }
    else if ( bPadOpened )
    {
        sithControl_SetGamepadKeyMuted(SITHCONTROL_HEALTH, true);
        JonesHealthChoiceGame_bMuted = true;
        if ( input.bHealthHeld && !JonesHealthChoiceGame_bWasHeld )
        {
            JonesHealthChoiceGame_Step(pPlayerThing);
        }
    }
    else if ( JonesHealthChoiceGame_bMuted )
    {
        // A press begun while the wheel was open stays muted until it reads released once.
        if ( !input.bHealthHeld )
        {
            JonesHealthChoiceGame_Unmute();
        }
    }

    JonesHealthChoiceGame_bWasHeld = input.bHealthHeld;
}
