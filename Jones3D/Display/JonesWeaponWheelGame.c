// Added: the weapon wheel's game connection; see JonesWeaponWheelGame.h. It reads the live
// devices once per rendered frame, lets one opener own the press (the pad's draw button and left
// stick, Modern keyboard Q, or the Health key, with the mouse pointer), passes the player's
// twelve places and the game's allowed state to the pure state machine and turns the one action
// into a queued key press (waiting up to one second of game time while weapons cannot be used,
// such as in the air). The pad part mutes its draw button and holds left-stick movement while
// open; the keyboard parts hold the camera look while open and for 100 ms after a normal close.
// An open wheel asks the fixed tick for slow motion, and a pad close while the stick is still
// pushed keeps the left stick held until the stick is centred or 400 ms of real time pass. The
// waiting select press is shared with the assigned weapon slots.
#include "JonesWeaponWheelGame.h"

#include <Jones3D/Display/JonesWeaponWheelCount.h> // Added: the stack-count rule
#include <Jones3D/Display/JonesWeaponPendingKey.h> // Added: the shared waiting select press
#include <Jones3D/Display/JonesHealthChoiceGame.h> // Added: the healing item choice's reset path
#include <Jones3D/Display/JonesWeaponSlotsGame.h> // Added: the assigned slots' reset path
#include <Jones3D/Display/JonesWeaponWheelAllowed.h> // Added: the shared player and allowed checks
#include <Jones3D/Display/JonesWeaponWheelOwner.h> // Added: one-device ownership
#include <Jones3D/Display/JonesWeaponWheelPointer.h> // Added: the keyboard's virtual mouse pointer
#include <Jones3D/Display/JonesHealthKeyMute.h> // Added: the Health key's keyboard mute
#include <Jones3D/Display/JonesWeaponWheelMouse.h> // Added: mouse page switching and right button

#include <Jones3D/Main/JonesFixedTick.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/World/sithWeapon.h>

#include <std/General/stdConfig.h>
#include <std/General/stdControl.h>
#include <std/General/stdKeys.h> // Added: STDKEY_Q

#include <string.h>

#define JONESWEAPONWHEEL_SLOWMOTION_SCALE 0.25f
#define JONESWEAPONWHEEL_POSTCLOSE_MOVE_THRESHOLD 0.3f
#define JONESWEAPONWHEEL_POSTCLOSE_MOVE_MS        400u
#define JONESWEAPONWHEEL_POSTCLOSE_LOOK_MS        100u // Added: late mouse movement after a keyboard close

// Added: the twelve places clockwise from the top: whip, pistol, Tokarev, Mauser, Simonov,
// submachine gun, shotgun, bazooka, grenade, satchel, machete, fists. A weapon always has the
// same place.
static const SithWeaponId JonesWeaponWheelGame_aPlaceWeapons[JONESWEAPONWHEEL_NUMPLACES] =
{
    SITHWEAPON_WHIP,
    SITHWEAPON_PISTOL,
    SITHWEAPON_TOKAREV,
    SITHWEAPON_MAUSER,
    SITHWEAPON_SIMONOV,
    SITHWEAPON_SUBMACHINE,
    SITHWEAPON_SHOTGUN,
    SITHWEAPON_BAZOOKA,
    SITHWEAPON_GRENADE,
    SITHWEAPON_SATCHEL,
    SITHWEAPON_MACHETE,
    SITHWEAPON_FISTS,
};

static bool JonesWeaponWheelGame_bEnabled      = J3D_QOL_VALUE(true, false);
static bool JonesWeaponWheelGame_bSlowMotion   = J3D_QOL_VALUE(true, false);
static bool JonesWeaponWheelGame_bLastButtonHeld;
static bool JonesWeaponWheelGame_bOpenedByPad; // Added: the open wheel's opener
// Added: keeps the left-stick movement hold after closing while the stick is still pushed.
static bool JonesWeaponWheelGame_bPostCloseMoveHold;
static uint32_t JonesWeaponWheelGame_msecPostCloseMoveStart;
// Added: which device owns the press, the keyboard's virtual pointer and the camera look hold
// kept for 100 ms after a keyboard close.
static JonesWeaponWheelOwnerState JonesWeaponWheelGame_owner;
static JonesWeaponWheelPointer JonesWeaponWheelGame_pointer;
static JonesHealthKeyMute JonesWeaponWheelGame_healthKeyMute;
static JonesWeaponWheelMouse JonesWeaponWheelGame_mouse;
static bool     JonesWeaponWheelGame_bPostCloseLookHold;
static uint32_t JonesWeaponWheelGame_msecPostCloseLookStart;
static bool     JonesWeaponWheelGame_bPostCloseLookHealthKey; // Added: which keyboard key closed
// Added: the widget snapshot, refreshed while open and kept through the closing fade.
static JonesWeaponWheelSnapshot JonesWeaponWheelGame_snapshot;
#ifdef J3D_TEST
static int JonesWeaponWheelGame_activeForTest = -1;
static int JonesWeaponWheelGame_openedByPadForTest = -1;
static int JonesWeaponWheelGame_keyboardActiveForTest = -1; // Added: test surface for the Q badge
#endif

static bool JonesWeaponWheelGame_IsStickBelowCloseThreshold(const JonesWeaponWheelInput* pInput)
{
    const float threshold = JONESWEAPONWHEEL_POSTCLOSE_MOVE_THRESHOLD;
    return pInput->stickX * pInput->stickX + pInput->stickY * pInput->stickY
        < threshold * threshold;
}

// Added: holds the left stick's X and Y axes of every joystick slot, or releases them.
static void JonesWeaponWheelGame_SetMovementHeld(bool bHeld)
{
    for ( size_t joyNum = 0; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        stdControl_SetAxisHeld(STDCONTROL_GET_JOYSTICK_AXIS_X(joyNum), bHeld);
        stdControl_SetAxisHeld(STDCONTROL_GET_JOYSTICK_AXIS_Y(joyNum), bHeld);
    }
}

void JonesWeaponWheelGame_LoadConfig(void)
{
#ifdef J3D_QOL_IMPROVEMENTS
    if ( stdConfig_HasStarted() )
    {
        JonesWeaponWheelGame_bEnabled = stdConfig_GetBool(
            JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, true);
        JonesWeaponWheelGame_bSlowMotion = stdConfig_GetBool(
            JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, true);
    }
    else
    {
        JonesWeaponWheelGame_bEnabled    = true;
        JonesWeaponWheelGame_bSlowMotion = true;
    }
#else
    JonesWeaponWheelGame_bEnabled    = false;
    JonesWeaponWheelGame_bSlowMotion = false;
#endif
}

bool JonesWeaponWheelGame_IsEnabled(void)
{
    return JonesWeaponWheelGame_bEnabled;
}

void JonesWeaponWheelGame_SetEnabled(bool bEnabled)
{
#ifdef J3D_QOL_IMPROVEMENTS
    if ( bEnabled == JonesWeaponWheelGame_bEnabled )
    {
        return;
    }

    JonesWeaponWheelGame_bEnabled = bEnabled;
    if ( stdConfig_HasStarted() )
    {
        (void)stdConfig_SetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, bEnabled);
    }
#else
    J3D_UNUSED(bEnabled);
    JonesWeaponWheelGame_bEnabled = false;
#endif
}

bool JonesWeaponWheelGame_IsSlowMotionEnabled(void)
{
    return JonesWeaponWheelGame_bSlowMotion;
}

void JonesWeaponWheelGame_SetSlowMotionEnabled(bool bEnabled)
{
#ifdef J3D_QOL_IMPROVEMENTS
    if ( bEnabled == JonesWeaponWheelGame_bSlowMotion )
    {
        return;
    }

    JonesWeaponWheelGame_bSlowMotion = bEnabled;
    if ( stdConfig_HasStarted() )
    {
        (void)stdConfig_SetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, bEnabled);
    }
#else
    J3D_UNUSED(bEnabled);
    JonesWeaponWheelGame_bSlowMotion = false;
#endif
}

static bool JonesWeaponWheelGame_IsPadActiveInternal(void)
{
    if ( !JonesWeaponWheelGame_bEnabled )
    {
        return false;
    }

    if ( !sithControl_IsModernGamepadStyle() )
    {
        return false;
    }

    if ( !JonesFixedTick_IsEnabled() )
    {
        return false;
    }

    return stdControl_GetNumJoysticks() > 0;
}

static bool JonesWeaponWheelGame_IsKeyboardActiveInternal(void)
{
    if ( !JonesWeaponWheelGame_bEnabled )
    {
        return false;
    }

    if ( !sithControl_IsModernKeyboardStyle() )
    {
        return false;
    }

    if ( !JonesFixedTick_IsEnabled() )
    {
        return false;
    }

    return !sithControl_IsKeyboardKeyBound(STDKEY_Q);
}

// Added: the Health key part does not need Q to be unbound.
static bool JonesWeaponWheelGame_IsHealthKeyActiveInternal(void)
{
    if ( !JonesWeaponWheelGame_bEnabled )
    {
        return false;
    }

    if ( !sithControl_IsModernKeyboardStyle() )
    {
        return false;
    }

    return JonesFixedTick_IsEnabled();
}

// Added: the drawing widget asks this to make its images ahead.
bool JonesWeaponWheelGame_IsActive(void)
{
#ifdef J3D_TEST
    if ( JonesWeaponWheelGame_activeForTest >= 0 )
    {
        return JonesWeaponWheelGame_activeForTest != 0;
    }
#endif

    return JonesWeaponWheelGame_IsPadActiveInternal()
        || JonesWeaponWheelGame_IsKeyboardActiveInternal()
        || JonesWeaponWheelGame_IsHealthKeyActiveInternal();
}

// Added: the Health key part is available (setting on, Modern keyboard style, fixed tick on).
bool JonesWeaponWheelGame_IsHealthKeyActive(void)
{
#ifdef J3D_TEST
    if ( JonesWeaponWheelGame_activeForTest >= 0 )
    {
        return JonesWeaponWheelGame_activeForTest != 0;
    }
#endif

    return JonesWeaponWheelGame_IsHealthKeyActiveInternal();
}

// Added: the Q keyboard part is available (setting on, Modern keyboard style, fixed tick on,
// no action bound to Q).
bool JonesWeaponWheelGame_IsKeyboardActive(void)
{
#ifdef J3D_TEST
    if ( JonesWeaponWheelGame_keyboardActiveForTest >= 0 )
    {
        return JonesWeaponWheelGame_keyboardActiveForTest != 0;
    }
    if ( JonesWeaponWheelGame_activeForTest >= 0 )
    {
        return JonesWeaponWheelGame_activeForTest != 0;
    }
#endif

    return JonesWeaponWheelGame_IsKeyboardActiveInternal();
}

// Added: the D-pad slots, their display, hint and icons follow the pad part only.
bool JonesWeaponWheelGame_IsPadActive(void)
{
#ifdef J3D_TEST
    if ( JonesWeaponWheelGame_activeForTest >= 0 )
    {
        return JonesWeaponWheelGame_activeForTest != 0;
    }
#endif

    return JonesWeaponWheelGame_IsPadActiveInternal();
}

#ifdef J3D_TEST
// Added: test surface for the widget tests.
void JonesWeaponWheelGame_SetActiveForTest(bool bUse, bool bActive)
{
    JonesWeaponWheelGame_activeForTest = bUse ? (bActive ? 1 : 0) : -1;
}

// Added: test surface for the healing hint's opener state.
void JonesWeaponWheelGame_SetOpenedByPadForTest(bool bUse, bool bOpened)
{
    JonesWeaponWheelGame_openedByPadForTest = bUse ? (bOpened ? 1 : 0) : -1;
}

// Added: test surface for the Q badge's part state.
void JonesWeaponWheelGame_SetKeyboardActiveForTest(bool bUse, bool bActive)
{
    JonesWeaponWheelGame_keyboardActiveForTest = bUse ? (bActive ? 1 : 0) : -1;
}
#endif

// Added: the widget asks the game file for each place's weapon instead of keeping its own list.
SithWeaponId JonesWeaponWheelGame_GetPlaceWeapon(int place)
{
    if ( place < 0 || place >= JONESWEAPONWHEEL_NUMPLACES )
    {
        return SITHWEAPON_NO_WEAPON;
    }
    return JonesWeaponWheelGame_aPlaceWeapons[place];
}

static SithThing* JonesWeaponWheelGame_PlayerThing(void)
{
    SithThing* pThing = sithPlayer_g_pLocalPlayerThing;
    if ( !pThing
        || pThing->type != SITH_THING_PLAYER
        || !pThing->thingInfo.actorInfo.pPlayer )
    {
        return NULL;
    }

    return pThing;
}

static bool JonesWeaponWheelGame_IsInAir(SithThingMoveStatus moveStatus)
{
    switch ( moveStatus )
    {
        case SITHPLAYERMOVE_JUMPFWD:
        case SITHPLAYERMOVE_JUMPUP:
        case SITHPLAYERMOVE_JUMPBACK:
        case SITHPLAYERMOVE_JUMPROLLBACK:
        case SITHPLAYERMOVE_JUMPROLLFWD:
        case SITHPLAYERMOVE_JUMPLEFT:
        case SITHPLAYERMOVE_JUMPRIGHT:
        case SITHPLAYERMOVE_LEAPFWD:
        case SITHPLAYERMOVE_FALLING:
            return true;

        default:
            return false;
    }
}

static void JonesWeaponWheelGame_FillPlaces(JonesWeaponWheelInput* pInput, SithThing* pThing)
{
    for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
    {
        const SithWeaponId weaponId = JonesWeaponWheelGame_aPlaceWeapons[i];
        pInput->aPlaces[i].weaponId = weaponId;
        if ( pThing )
        {
            pInput->aPlaces[i].bOwned     = sithInventory_GetInventory(pThing, weaponId) != 0.0f;
            pInput->aPlaces[i].bAvailable = sithInventory_IsInventoryAvailable(pThing, weaponId) != 0;
        }
        else
        {
            pInput->aPlaces[i].bOwned    = false;
            pInput->aPlaces[i].bAvailable = false;
        }
    }

    pInput->weaponInHand = pThing
        ? sithQuickSelect_GetWeaponInHand(pThing)
        : SITHWEAPON_NO_WEAPON;
}

void JonesWeaponWheelGame_Reset(void)
{
    JonesWeaponWheel_Reset();
    JonesWeaponPendingKey_Clear();
    JonesWeaponSlotsGame_Reset();
    JonesHealthChoiceGame_Reset(); // Added
    JonesWeaponWheelGame_bLastButtonHeld     = false;
    JonesWeaponWheelGame_bOpenedByPad        = false;
    JonesWeaponWheelGame_bPostCloseMoveHold  = false;
    JonesWeaponWheelGame_msecPostCloseMoveStart = 0u;
    JonesWeaponWheelGame_bPostCloseLookHold  = false;
    JonesWeaponWheelGame_msecPostCloseLookStart = 0u;
    JonesWeaponWheelGame_bPostCloseLookHealthKey = false;
    JonesWeaponWheelOwner_Reset(&JonesWeaponWheelGame_owner); // Added
    JonesWeaponWheelPointer_Reset(&JonesWeaponWheelGame_pointer); // Added
    JonesHealthKeyMute_Reset(&JonesWeaponWheelGame_healthKeyMute); // Added
    JonesWeaponWheelMouse_Reset(&JonesWeaponWheelGame_mouse); // Added
    JonesWeaponWheelInput_Reset(); // Added
    // Added: a reset or a level change hides the wheel at once and releases the held movement.
    memset(&JonesWeaponWheelGame_snapshot, 0, sizeof(JonesWeaponWheelGame_snapshot));
    JonesWeaponWheelGame_snapshot.pointedPlace = -1;
    JonesWeaponWheelGame_SetMovementHeld(false);
    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, false);
    sithModernCamera_HoldLook(false);
}

// Added: fills the widget snapshot from the open place state and the player inventory.
static void JonesWeaponWheelGame_RefreshSnapshot(const JonesWeaponWheelState* pState,
    SithThing* pThing)
{
    JonesWeaponWheelSnapshot snapshot;
    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.bValid = true;
    snapshot.pointedPlace = pState ? pState->pointedPlace : -1;
    snapshot.drawWeapon = pThing
        ? sithQuickSelect_GetDrawWeapon(pThing)
        : SITHWEAPON_NO_WEAPON; // Added: the Q badge's weapon

    const SithPlayer* pPlayer = pThing ? pThing->thingInfo.actorInfo.pPlayer : NULL;
    const bool bElectricWhip = pThing
        && (pThing->thingInfo.actorInfo.flags & SITH_AF_ELECTRICWHIP) != 0;
    for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
    {
        const SithWeaponId weaponId = JonesWeaponWheelGame_aPlaceWeapons[i];
        JonesWeaponWheelPlaceSnapshot* pOut = &snapshot.aPlaces[i];
        pOut->count = JONESWEAPONWHEEL_COUNT_NONE;
        if ( !pState || !pPlayer )
        {
            continue;
        }

        pOut->bUsable = pState->aPlaces[i].bOwned && pState->aPlaces[i].bAvailable;
        if ( (size_t)weaponId >= SITHINVENTORY_MAXTYPES )
        {
            continue;
        }

        const SithInventoryItemStatus status = pPlayer->aItems[weaponId].status;
        pOut->bFound    = (status & SITHINVENTORY_ITEM_FOUND) != 0;
        pOut->bDisabled = (status & SITHINVENTORY_ITEM_DISABLED) != 0;
        const float amount = pThing ? sithInventory_GetInventory(pThing, weaponId) : 0.0f;
        pOut->count = JonesWeaponWheelCount_Get(weaponId, amount, pOut->bFound, bElectricWhip);
    }

    JonesWeaponWheelGame_snapshot = snapshot;
}

// Added: a pad close while the stick is still pushed keeps the left-stick movement held
// until the stick has been below 0.3 once or 400 ms of real time have passed, so Indy does
// not run off when the draw button is let go. A close for any other reason (not allowed,
// focus lost, the pad part inactive) releases it at once; Reset and the inactive path
// release it through Reset. A keyboard wheel does not hold the stick.
static void JonesWeaponWheelGame_UpdateMovementHold(const JonesWeaponWheelInput* pInput,
    bool bWasOpen, bool bOpen, JonesWeaponWheelDevice owner, bool bOwnerPadActive,
    bool bOwnerDisconnected, bool bBaseAllowed)
{
    const bool bPadOwnedOpen = bOpen
        && owner == JONESWEAPONWHEELDEVICE_PAD
        && bOwnerPadActive
        && !bOwnerDisconnected;
    if ( bOpen )
    {
        JonesWeaponWheelGame_bPostCloseMoveHold     = false;
        JonesWeaponWheelGame_msecPostCloseMoveStart = 0u;
    }
    else if ( JonesWeaponWheelGame_bPostCloseMoveHold )
    {
        if ( !bBaseAllowed
            || !pInput->bFocused
            || JonesWeaponWheelGame_IsStickBelowCloseThreshold(pInput)
            || (uint32_t)(pInput->msecNow - JonesWeaponWheelGame_msecPostCloseMoveStart)
                >= JONESWEAPONWHEEL_POSTCLOSE_MOVE_MS )
        {
            JonesWeaponWheelGame_bPostCloseMoveHold = false;
        }
    }
    else if ( bWasOpen
        && owner == JONESWEAPONWHEELDEVICE_PAD
        && bOwnerPadActive
        && !bOwnerDisconnected
        && bBaseAllowed
        && pInput->bFocused
        && !JonesWeaponWheelGame_IsStickBelowCloseThreshold(pInput) )
    {
        JonesWeaponWheelGame_bPostCloseMoveHold     = true;
        JonesWeaponWheelGame_msecPostCloseMoveStart = pInput->msecNow;
    }

    JonesWeaponWheelGame_SetMovementHeld(bPadOwnedOpen || JonesWeaponWheelGame_bPostCloseMoveHold);
}

// Added: a keyboard-opened wheel holds the camera look while open and for 100 ms after a
// normal close, because the last tick's mouse movement arrives late. A pad wheel never holds
// the camera; a style change, focus loss, disallowed state or reset releases the look at once.
static void JonesWeaponWheelGame_UpdateLookHold(const JonesWeaponWheelInput* pInput,
    bool bWasOpen, bool bOpen, JonesWeaponWheelDevice owner, bool bOwnerKeyActive,
    bool bOwnerDisconnected, bool bKeyActive, bool bBaseAllowed)
{
    const bool bKeyboardOwner = JonesWeaponWheelOwner_IsKeyboardKey(owner);
    const bool bKeyOwnedOpen = bOpen
        && bKeyboardOwner
        && bOwnerKeyActive
        && !bOwnerDisconnected;
    bool bLookHeld = false;
    if ( bOpen )
    {
        bLookHeld = bKeyOwnedOpen;
        JonesWeaponWheelGame_bPostCloseLookHold     = false;
        JonesWeaponWheelGame_msecPostCloseLookStart = 0u;
    }
    else if ( bWasOpen
        && bKeyboardOwner
        && bOwnerKeyActive
        && !bOwnerDisconnected
        && bBaseAllowed
        && pInput->bFocused )
    {
        JonesWeaponWheelGame_bPostCloseLookHold     = true;
        JonesWeaponWheelGame_msecPostCloseLookStart = pInput->msecNow;
        bLookHeld = true;
    }
    else if ( JonesWeaponWheelGame_bPostCloseLookHold )
    {
        if ( !bKeyActive
            || !bBaseAllowed
            || !pInput->bFocused
            || (uint32_t)(pInput->msecNow - JonesWeaponWheelGame_msecPostCloseLookStart)
                >= JONESWEAPONWHEEL_POSTCLOSE_LOOK_MS )
        {
            JonesWeaponWheelGame_bPostCloseLookHold = false;
        }
        bLookHeld = JonesWeaponWheelGame_bPostCloseLookHold;
    }
    sithModernCamera_HoldLook(bLookHeld);
}

void JonesWeaponWheelGame_UpdateFrame(void)
{
    bool bPadActive;
    bool bKeyActive;
    bool bHealthKeyActive;
#ifdef J3D_TEST
    if ( JonesWeaponWheelGame_activeForTest >= 0 )
    {
        bPadActive = JonesWeaponWheelGame_activeForTest != 0;
        bKeyActive = false;
        bHealthKeyActive = false;
    }
    else
#endif
    {
        bPadActive = JonesWeaponWheelGame_IsPadActiveInternal();
        bKeyActive = JonesWeaponWheelGame_IsKeyboardActiveInternal();
        bHealthKeyActive = JonesWeaponWheelGame_IsHealthKeyActiveInternal();
    }

    if ( !bPadActive && !bKeyActive && !bHealthKeyActive )
    {
        JonesWeaponWheelGame_Reset();
        return;
    }

    // Added: the pad's draw key is muted only while its part is active.
    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, bPadActive);

    JonesWeaponWheelInput input;
    memset(&input, 0, sizeof(input));
    JonesWeaponWheelInput_Read(&input);

    const bool   bRawPadHeld       = input.bButtonHeld;
    const bool   bRawKeyHeld       = input.bKeyHeld;
    const bool   bRawHealthKeyHeld = input.bHealthKeyHeld;
    const bool   bRawSetButtonHeld = input.bSetButtonHeld;
    const int    pageSteps         = input.pageSteps;
    const double rawMouseX         = input.mouseDeltaX;
    const double rawMouseY         = input.mouseDeltaY;

    bool bOwnerDisconnected = false;
    const JonesWeaponWheelDevice owner = JonesWeaponWheelOwner_Update(
        &JonesWeaponWheelGame_owner, bPadActive, bKeyActive, bHealthKeyActive,
        bRawPadHeld, bRawKeyHeld, bRawHealthKeyHeld,
        &bOwnerDisconnected); // Added: one holder until its button is released

    JonesWeaponWheelOwnerFlags ownerFlags;
    JonesWeaponWheelOwner_Resolve(owner, bPadActive, bKeyActive, bHealthKeyActive,
        bRawPadHeld, bRawKeyHeld, bRawHealthKeyHeld, &ownerFlags);
    const bool bWasOpen = JonesWeaponWheel_IsOpen();
    const bool bPageWasShown = JonesHealthChoiceGame_IsPageShown();

    // Added: a wheel notch on a keyboard-opened wheel switches the page once per 150 ms and
    // puts the virtual pointer back to the centre.
    JonesWeaponWheelPageState page;
    const bool bTogglePage = JonesWeaponWheelMouse_UpdatePage(&JonesWeaponWheelGame_mouse,
        input.msecNow, owner, bPadActive, bKeyActive, bHealthKeyActive, ownerFlags.bHeld,
        bOwnerDisconnected, bWasOpen, bPageWasShown, pageSteps, &page);
    if ( bTogglePage )
    {
        JonesWeaponWheelPointer_Reset(&JonesWeaponWheelGame_pointer);
    }

    // Added: only the owner points the wheel; the keyboard points it with the virtual pointer,
    // which starts at the centre each time the wheel opens and ignores movement before it.
    if ( ownerFlags.bKeyboardKeyActive )
    {
        if ( bWasOpen && !bTogglePage )
        {
            JonesWeaponWheelPointer_Add(&JonesWeaponWheelGame_pointer, rawMouseX, rawMouseY);
        }
        else
        {
            JonesWeaponWheelPointer_Reset(&JonesWeaponWheelGame_pointer);
        }
        input.stickX = (float)JonesWeaponWheelPointer_GetX(&JonesWeaponWheelGame_pointer);
        input.stickY = (float)JonesWeaponWheelPointer_GetY(&JonesWeaponWheelGame_pointer);
    }

    if ( bOwnerDisconnected )
    {
        input.bButtonHeld = owner == JONESWEAPONWHEELDEVICE_PAD ? bRawPadHeld
            : owner == JONESWEAPONWHEELDEVICE_KEYBOARD ? bRawKeyHeld : bRawHealthKeyHeld;
    }
    else
    {
        input.bButtonHeld = ownerFlags.bHeld;
    }
    input.bOtherPage = page.bOtherPage;
    // Added: a Health key tap is never lost when a slow frame spans the whole press.
    input.bUnopenedReleaseIsTap = owner == JONESWEAPONWHEELDEVICE_HEALTHKEY;

    SithThing* pLivePlayer  = JonesWeaponWheelAllowed_LivePlayer();
    SithThing* pPlayerThing = JonesWeaponWheelGame_PlayerThing();
    JonesWeaponWheelGame_FillPlaces(&input, pPlayerThing);

    const bool bBaseAllowed = JonesWeaponWheelAllowed_IsBaseAllowed(pLivePlayer);
    JonesHealthKeyMute_Update(&JonesWeaponWheelGame_healthKeyMute, bHealthKeyActive,
        bBaseAllowed, bRawHealthKeyHeld); // Added: the Health key's keyboard mute

    const bool bWeaponsUsable = pLivePlayer
        ? (sithWeapon_IsLocalPlayerUnableToUseWeapon() == 0)
        : false;
    const bool bInAir = pLivePlayer
        ? JonesWeaponWheelGame_IsInAir(pLivePlayer->moveStatus)
        : false;

    // Added: opening needs weapons usable or Indy in the air; once open a jump does not close it.
    // The Health key opens on base allowed alone, also while weapons cannot be used.
    input.bAllowed = bBaseAllowed
        && (owner == JONESWEAPONWHEELDEVICE_HEALTHKEY || bWasOpen || bWeaponsUsable || bInAir);
    if ( bOwnerDisconnected )
    {
        // Added: the owning part becoming inactive closes without a pick.
        input.bAllowed = false;
    }

    const bool bNewPress = input.bButtonHeld && !JonesWeaponWheelGame_bLastButtonHeld;
    JonesWeaponWheelGame_bLastButtonHeld = input.bButtonHeld;
    if ( bNewPress && owner != JONESWEAPONWHEELDEVICE_HEALTHKEY )
    {
        JonesWeaponPendingKey_Clear();
    }

    if ( !bBaseAllowed || !input.bFocused )
    {
        JonesWeaponPendingKey_Clear();
    }

    JonesWeaponWheelOutput output;
    JonesWeaponWheel_Update(&input, &output);

    // Added: hand the frame's pointing stick and a release on the other page to the healing page.
    JonesHealthChoiceGame_OfferWheelFrame(input.stickX, input.stickY,
        output.result == JONESWEAPONWHEEL_RESULT_OTHERPAGE);

    // Added: refresh the widget snapshot each open frame; the last one stays while fading out.
    const JonesWeaponWheelState* pState = JonesWeaponWheel_GetState();
    if ( pState->bOpen )
    {
        JonesWeaponWheelGame_RefreshSnapshot(pState, pPlayerThing);
    }

    if ( output.result == JONESWEAPONWHEEL_RESULT_TOGGLE
        || output.result == JONESWEAPONWHEEL_RESULT_SELECT )
    {
        if ( output.result == JONESWEAPONWHEEL_RESULT_TOGGLE
            && owner == JONESWEAPONWHEELDEVICE_HEALTHKEY )
        {
            sithControl_QueueKeyPress(SITHCONTROL_HEALTH); // Added: a Health key tap heals
        }
        else
        {
            SithControlFunction keyId = (SithControlFunction)-1;
            if ( output.result == JONESWEAPONWHEEL_RESULT_TOGGLE )
            {
                keyId = SITHCONTROL_WEAPONTOGGLE;
            }
            else
            {
                keyId = sithWeapon_GetControlKeyForWeapon(output.weaponId);
            }

            if ( (int)keyId >= 0 )
            {
                // Added: a pick or tap while weapons cannot be used (in the air) waits for them
                // to become usable, for at most one second of game time; a newer pick replaces it.
                JonesWeaponPendingKey_Submit(keyId, bWeaponsUsable);
            }
        }
    }

    const bool bOpen = JonesWeaponWheel_IsOpen();
    if ( bOpen && !bWasOpen )
    {
        JonesWeaponWheelGame_bOpenedByPad = owner == JONESWEAPONWHEELDEVICE_PAD; // Added
        JonesWeaponWheelGame_bPostCloseLookHealthKey =
            owner == JONESWEAPONWHEELDEVICE_HEALTHKEY; // Added
        JonesWeaponWheelPointer_Reset(&JonesWeaponWheelGame_pointer); // Added
    }
    if ( !bOpen )
    {
        JonesWeaponWheelGame_bOpenedByPad = false; // Added
    }

    const bool bSetPressed = JonesWeaponWheelMouse_UpdateButton(&JonesWeaponWheelGame_mouse,
        bOpen && !JonesWeaponWheelGame_bOpenedByPad, page.bOtherPage, bRawSetButtonHeld); // Added
    JonesHealthChoiceGame_OfferPage(page.bShowPage, page.bBackPage, bSetPressed); // Added

    JonesWeaponPendingKey_Update(bBaseAllowed, input.bFocused, bWeaponsUsable);

    JonesWeaponWheelGame_UpdateMovementHold(&input, bWasOpen, bOpen, owner,
        ownerFlags.bPadActive, bOwnerDisconnected, bBaseAllowed);
    JonesWeaponWheelGame_UpdateLookHold(&input, bWasOpen, bOpen, owner,
        ownerFlags.bKeyboardKeyActive, bOwnerDisconnected,
        JonesWeaponWheelGame_bPostCloseLookHealthKey ? bHealthKeyActive : bKeyActive,
        bBaseAllowed);

    if ( bOpen && JonesWeaponWheelGame_bSlowMotion )
    {
        JonesFixedTick_RequestTimeScale(JONESWEAPONWHEEL_SLOWMOTION_SCALE);
    }
}

bool JonesWeaponWheelGame_IsOpenedByPad(void)
{
#ifdef J3D_TEST
    if ( JonesWeaponWheelGame_openedByPadForTest >= 0 )
    {
        return JonesWeaponWheelGame_openedByPadForTest != 0;
    }
#endif
    return JonesWeaponWheelGame_bOpenedByPad;
}

const JonesWeaponWheelState* JonesWeaponWheelGame_GetState(void)
{
    return JonesWeaponWheel_GetState();
}

// Added: the widget snapshot for the present overlay.
const JonesWeaponWheelSnapshot* JonesWeaponWheelGame_GetSnapshot(void)
{
    return &JonesWeaponWheelGame_snapshot;
}
