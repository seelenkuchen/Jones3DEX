// Added: the healing item choice's game connection; see JonesHealthChoiceGame.h. One rendered
// frame sets the choice active with the assigned slots or the Health key part, mutes the pad's
// health and lighter bindings while a pad-opened wheel is open (both pages), drives the pure
// healing page and queues its one-shot use request. Once muted, each binding stays muted until
// its button reads released once, also in refused states; only reset and inactive frames unmute
// a held button. Safe with no player, during level changes, cutscenes, death and focus loss.
#include "JonesHealthChoiceGame.h"

#include <Jones3D/Display/JonesHealthPage.h>
#include <Jones3D/Display/JonesWeaponSlotsGame.h>
#include <Jones3D/Display/JonesWeaponWheel.h>
#include <Jones3D/Display/JonesWeaponWheelAllowed.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithQuickSelect.h>

#include <string.h>

static bool JonesHealthChoiceGame_bWasHeld;
static bool JonesHealthChoiceGame_bWasLighterHeld;
static bool JonesHealthChoiceGame_bMuted;
static bool JonesHealthChoiceGame_bLighterMuted;
static JonesHealthPage JonesHealthChoiceGame_page;
static float JonesHealthChoiceGame_stickX;
static float JonesHealthChoiceGame_stickY;
static bool JonesHealthChoiceGame_bReleasedOnPage;
static bool JonesHealthChoiceGame_bShowPage;
static bool JonesHealthChoiceGame_bBackPage;
static bool JonesHealthChoiceGame_bSetPressed;
static JonesHealthChoiceSnapshot JonesHealthChoiceGame_snapshot;

static void JonesHealthChoiceGame_UnmuteHealth(void)
{
    if ( JonesHealthChoiceGame_bMuted )
    {
        sithControl_SetGamepadKeyMuted(SITHCONTROL_HEALTH, false);
        JonesHealthChoiceGame_bMuted = false;
    }
}

static void JonesHealthChoiceGame_UnmuteLighter(void)
{
    if ( JonesHealthChoiceGame_bLighterMuted )
    {
        sithControl_SetGamepadKeyMuted(SITHCONTROL_LIGHTERTOGGLE, false);
        JonesHealthChoiceGame_bLighterMuted = false;
    }
}

static void JonesHealthChoiceGame_ClearOffer(void)
{
    JonesHealthChoiceGame_stickX        = 0.0f;
    JonesHealthChoiceGame_stickY        = 0.0f;
    JonesHealthChoiceGame_bReleasedOnPage = false;
    JonesHealthChoiceGame_bShowPage     = false;
    JonesHealthChoiceGame_bBackPage     = false;
    JonesHealthChoiceGame_bSetPressed   = false;
}

void JonesHealthChoiceGame_Reset(void)
{
    // A button already held when the state resets must be released once before it acts again.
    JonesHealthChoiceGame_bWasHeld        = true;
    JonesHealthChoiceGame_bWasLighterHeld = true;
    JonesHealthChoiceGame_UnmuteHealth();
    JonesHealthChoiceGame_UnmuteLighter();
    JonesHealthPage_Reset(&JonesHealthChoiceGame_page);
    JonesHealthChoiceGame_ClearOffer();
    sithHealthChoice_SetActive(false);
    memset(&JonesHealthChoiceGame_snapshot, 0, sizeof(JonesHealthChoiceGame_snapshot));
    JonesHealthChoiceGame_snapshot.pointedPlace = -1;
}

void JonesHealthChoiceGame_OfferWheelFrame(float stickX, float stickY, bool bReleasedOnPage)
{
    JonesHealthChoiceGame_stickX          = stickX;
    JonesHealthChoiceGame_stickY          = stickY;
    JonesHealthChoiceGame_bReleasedOnPage = bReleasedOnPage;
}

void JonesHealthChoiceGame_OfferPage(bool bShow, bool bBack, bool bSet)
{
    JonesHealthChoiceGame_bShowPage   = bShow;
    JonesHealthChoiceGame_bBackPage   = bBack;
    JonesHealthChoiceGame_bSetPressed = bSet;
}

bool JonesHealthChoiceGame_IsPageShown(void)
{
    return JonesHealthChoiceGame_page.bShown;
}

static void JonesHealthChoiceGame_RefreshSnapshot(SithThing* pThing)
{
    JonesHealthChoiceSnapshot snapshot;
    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.bValid      = true;
    snapshot.bPageShown  = JonesHealthChoiceGame_page.bShown;
    snapshot.pointedPlace = JonesHealthChoiceGame_page.pointing.pointedPlace;
    snapshot.bHasPointed = JonesHealthChoiceGame_page.pointing.bHasPointed;
    snapshot.setItem     = sithHealthChoice_Get();
    snapshot.bPoisoned   = pThing
        && (pThing->thingInfo.actorInfo.flags & SITH_AF_POISONED) != 0;

    for ( int i = 0; i < JONESHEALTHPAGE_NUMPLACES; ++i )
    {
        const int itemId = JonesHealthPage_GetItem(i);
        JonesHealthChoicePlaceSnapshot* pPlace = &snapshot.aPlaces[i];
        pPlace->itemId = itemId;
        if ( !pThing || itemId == 0 )
        {
            continue;
        }

        pPlace->bCarried = sithQuickSelect_CarriesHealthItem(pThing, itemId);
        pPlace->bUsable  = sithQuickSelect_CanUseHealthItemNow(pThing, itemId);
        const float amount = sithInventory_GetInventory(pThing, (size_t)itemId);
        pPlace->count = amount > 0.0f ? (int)amount : 0;
    }

    JonesHealthChoiceGame_snapshot = snapshot;
}

void JonesHealthChoiceGame_UpdateFrame(void)
{
#ifdef J3D_QOL_IMPROVEMENTS
    const bool bActive = JonesWeaponSlotsGame_IsActive()
        || JonesWeaponWheelGame_IsHealthKeyActive();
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

    const float stickX = JonesHealthChoiceGame_stickX;
    const float stickY = JonesHealthChoiceGame_stickY;
    const bool bReleasedOnPage = JonesHealthChoiceGame_bReleasedOnPage;
    const bool bShowPage       = JonesHealthChoiceGame_bShowPage;
    const bool bBackPage       = JonesHealthChoiceGame_bBackPage;
    const bool bSetPressed     = JonesHealthChoiceGame_bSetPressed;
    JonesHealthChoiceGame_ClearOffer();

    SithThing* pPlayerThing = JonesWeaponWheelAllowed_LivePlayer();
    const bool bAllowed = pPlayerThing
        && JonesWeaponWheelAllowed_IsBaseAllowed(pPlayerThing)
        && input.bFocused;
    const JonesWeaponWheelState* pWheel = JonesWeaponWheelGame_GetState();
    const bool bWheelOpen = pWheel && pWheel->bOpen;
    const bool bPadOpened = bWheelOpen && JonesWeaponWheelGame_IsOpenedByPad();
    const bool bKeyOpened = bWheelOpen && !JonesWeaponWheelGame_IsOpenedByPad();

    const bool bHealthEdge  = input.bHealthHeld
        && !JonesHealthChoiceGame_bWasHeld;
    const bool bLighterEdge = input.bLighterHeld
        && !JonesHealthChoiceGame_bWasLighterHeld;

    if ( !bAllowed )
    {
        // Refused states (death, cutscene, focus loss) close the page without an action and
        // drop a waiting use request; a mute still waits for its button to read released once.
        if ( JonesHealthChoiceGame_bMuted && !input.bHealthHeld )
        {
            JonesHealthChoiceGame_UnmuteHealth();
        }
        if ( JonesHealthChoiceGame_bLighterMuted && !input.bLighterHeld )
        {
            JonesHealthChoiceGame_UnmuteLighter();
        }
        JonesHealthPage_Reset(&JonesHealthChoiceGame_page);
        (void)sithHealthChoice_TakeUseRequest();
    }
    else
    {
        if ( bPadOpened )
        {
            sithControl_SetGamepadKeyMuted(SITHCONTROL_HEALTH, true);
            JonesHealthChoiceGame_bMuted = true;
            sithControl_SetGamepadKeyMuted(SITHCONTROL_LIGHTERTOGGLE, true);
            JonesHealthChoiceGame_bLighterMuted = true;
        }
        else
        {
            // A press begun while the wheel was open stays muted until it reads released once.
            if ( JonesHealthChoiceGame_bMuted && !input.bHealthHeld )
            {
                JonesHealthChoiceGame_UnmuteHealth();
            }
            if ( JonesHealthChoiceGame_bLighterMuted && !input.bLighterHeld )
            {
                JonesHealthChoiceGame_UnmuteLighter();
            }
        }

        // The release frame closes the weapon wheel, so the offered release keeps the page open
        // for its one action. A keyboard-opened wheel also keeps a shown page open.
        const bool bPageWheelOpen = bPadOpened
            || (bKeyOpened && (bShowPage || JonesHealthChoiceGame_page.bShown))
            || (bReleasedOnPage && JonesHealthChoiceGame_page.bShown);
        JonesHealthPageInput pageInput;
        memset(&pageInput, 0, sizeof(pageInput));
        pageInput.bWheelOpen       = bPageWheelOpen;
        pageInput.bReleasedOnPage  = bReleasedOnPage;
        pageInput.stickX           = stickX;
        pageInput.stickY           = stickY;
        pageInput.bHealthPressed   = bPadOpened && bHealthEdge;
        pageInput.bLighterPressed  = bPadOpened && bLighterEdge;
        pageInput.bShowPressed     = bShowPage;
        pageInput.bSetPressed      = bSetPressed;
        pageInput.bBackPressed     = bBackPage;
        pageInput.setItem          = sithHealthChoice_Get();
        for ( int i = 0; i < JONESHEALTHPAGE_NUMPLACES; ++i )
        {
            const int itemId = JonesHealthPage_GetItem(i);
            pageInput.aPlaces[i].bCarried =
                sithQuickSelect_CarriesHealthItem(pPlayerThing, itemId);
            pageInput.aPlaces[i].bUsable =
                sithQuickSelect_CanUseHealthItemNow(pPlayerThing, itemId);
        }

        JonesHealthPageOutput pageOutput;
        JonesHealthPage_Update(&JonesHealthChoiceGame_page, &pageInput, &pageOutput);
        if ( pageOutput.result == JONESHEALTHPAGE_RESULT_SET )
        {
            sithHealthChoice_Set(pageOutput.itemId);
        }
        else if ( pageOutput.result == JONESHEALTHPAGE_RESULT_USE )
        {
            sithHealthChoice_RequestUse(pageOutput.itemId);
        }

        if ( bWheelOpen )
        {
            JonesHealthChoiceGame_RefreshSnapshot(pPlayerThing);
        }
    }

    JonesHealthChoiceGame_bWasHeld        = input.bHealthHeld;
    JonesHealthChoiceGame_bWasLighterHeld = input.bLighterHeld;
}

const JonesHealthChoiceSnapshot* JonesHealthChoiceGame_GetSnapshot(void)
{
    return &JonesHealthChoiceGame_snapshot;
}
