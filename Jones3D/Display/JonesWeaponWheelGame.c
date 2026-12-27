// Added: the weapon wheel's game connection; see JonesWeaponWheelGame.h. It reads the live
// devices once per rendered frame, lets one device own the press (the pad's draw button and left
// stick, or Modern keyboard Q and the mouse pointer), passes the player's twelve places and the
// game's allowed state to the pure state machine and turns the one action into a queued key
// press (waiting up to one second of game time while weapons cannot be used, such as in the
// air). The pad part mutes its draw button and holds left-stick movement while open; the
// keyboard part holds the camera look while open and for 100 ms after a normal close. An open
// wheel asks the fixed tick for slow motion, and a pad close while the stick is still pushed
// keeps the left stick held until the stick is centred or 400 ms of real time pass. The waiting
// select press is shared with the assigned weapon slots.
#include "JonesWeaponWheelGame.h"

#include <Jones3D/Display/JonesWeaponWheelCount.h> // Added: the stack-count rule
#include <Jones3D/Display/JonesWeaponPendingKey.h> // Added: the shared waiting select press
#include <Jones3D/Display/JonesHealthChoiceGame.h> // Added: the healing item choice's reset path
#include <Jones3D/Display/JonesWeaponSlotsGame.h> // Added: the assigned slots' reset path
#include <Jones3D/Display/JonesWeaponWheelAllowed.h> // Added: the shared player and allowed checks
#include <Jones3D/Display/JonesWeaponWheelOwner.h> // Added: one-device ownership
#include <Jones3D/Display/JonesWeaponWheelPointer.h> // Added: the keyboard's virtual mouse pointer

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
static bool     JonesWeaponWheelGame_bPostCloseLookHold;
static uint32_t JonesWeaponWheelGame_msecPostCloseLookStart;
// Added: the widget snapshot, refreshed while open and kept through the closing fade.
static JonesWeaponWheelSnapshot JonesWeaponWheelGame_snapshot;
#ifdef J3D_TEST
static int JonesWeaponWheelGame_activeForTest = -1;
static int JonesWeaponWheelGame_openedByPadForTest = -1;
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
        || JonesWeaponWheelGame_IsKeyboardActiveInternal();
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
    JonesWeaponWheelOwner_Reset(&JonesWeaponWheelGame_owner); // Added
    JonesWeaponWheelPointer_Reset(&JonesWeaponWheelGame_pointer); // Added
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
    const bool bKeyOwnedOpen = bOpen
        && owner == JONESWEAPONWHEELDEVICE_KEYBOARD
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
        && owner == JONESWEAPONWHEELDEVICE_KEYBOARD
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
#ifdef J3D_TEST
    if ( JonesWeaponWheelGame_activeForTest >= 0 )
    {
        bPadActive = JonesWeaponWheelGame_activeForTest != 0;
        bKeyActive = false;
    }
    else
#endif
    {
        bPadActive = JonesWeaponWheelGame_IsPadActiveInternal();
        bKeyActive = JonesWeaponWheelGame_IsKeyboardActiveInternal();
    }

    if ( !bPadActive && !bKeyActive )
    {
        JonesWeaponWheelGame_Reset();
        return;
    }

    // Added: the pad's draw key is muted only while its part is active.
    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, bPadActive);

    JonesWeaponWheelInput input;
    memset(&input, 0, sizeof(input));
    JonesWeaponWheelInput_Read(&input);

    const bool   bRawPadHeld = input.bButtonHeld;
    const bool   bRawKeyHeld = input.bKeyHeld;
    const float  rawPadStickX = input.stickX;
    const float  rawPadStickY = input.stickY;
    const double rawMouseX   = input.mouseDeltaX;
    const double rawMouseY   = input.mouseDeltaY;

    bool bOwnerDisconnected = false;
    const JonesWeaponWheelDevice owner = JonesWeaponWheelOwner_Update(
        &JonesWeaponWheelGame_owner, bPadActive, bKeyActive, bRawPadHeld, bRawKeyHeld,
        &bOwnerDisconnected); // Added: one holder until its button is released

    const bool bOwnerPadActive = owner == JONESWEAPONWHEELDEVICE_PAD && bPadActive;
    const bool bOwnerKeyActive = owner == JONESWEAPONWHEELDEVICE_KEYBOARD && bKeyActive;
    const bool bOwnerHeld = owner == JONESWEAPONWHEELDEVICE_PAD
        ? (bPadActive && bRawPadHeld)
        : owner == JONESWEAPONWHEELDEVICE_KEYBOARD
            ? (bKeyActive && bRawKeyHeld)
            : false;
    const bool bWasOpen = JonesWeaponWheel_IsOpen();

    // Added: only the owner points the wheel; the keyboard points it with the virtual pointer,
    // which starts at the centre each time the wheel opens and ignores movement before it.
    if ( bOwnerKeyActive )
    {
        if ( bWasOpen )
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
        input.bButtonHeld = owner == JONESWEAPONWHEELDEVICE_PAD ? bRawPadHeld : bRawKeyHeld;
    }
    else
    {
        input.bButtonHeld = bOwnerHeld;
    }
    input.bSuppressTap = owner == JONESWEAPONWHEELDEVICE_KEYBOARD; // Added: a Q tap does nothing
    input.bOtherPage   = bPadActive && JonesHealthChoiceGame_IsPageShown(); // Added: the healing page hides the weapon places

    SithThing* pLivePlayer  = JonesWeaponWheelAllowed_LivePlayer();
    SithThing* pPlayerThing = JonesWeaponWheelGame_PlayerThing();
    JonesWeaponWheelGame_FillPlaces(&input, pPlayerThing);

    const bool bBaseAllowed = JonesWeaponWheelAllowed_IsBaseAllowed(pLivePlayer);
    const bool bWeaponsUsable = pLivePlayer
        ? (sithWeapon_IsLocalPlayerUnableToUseWeapon() == 0)
        : false;
    const bool bInAir = pLivePlayer
        ? JonesWeaponWheelGame_IsInAir(pLivePlayer->moveStatus)
        : false;

    // Added: opening needs weapons usable or Indy in the air; once open a jump does not close it.
    input.bAllowed = bBaseAllowed && (bWasOpen || bWeaponsUsable || bInAir);
    if ( bOwnerDisconnected )
    {
        // Added: the owning part becoming inactive closes without a pick.
        input.bAllowed = false;
    }

    const bool bNewPress = input.bButtonHeld && !JonesWeaponWheelGame_bLastButtonHeld;
    JonesWeaponWheelGame_bLastButtonHeld = input.bButtonHeld;
    if ( bNewPress && owner != JONESWEAPONWHEELDEVICE_KEYBOARD )
    {
        // Added: a keyboard Q tap does nothing, so it leaves a waiting pick until the wheel opens.
        JonesWeaponPendingKey_Clear();
    }

    if ( !bBaseAllowed || !input.bFocused )
    {
        JonesWeaponPendingKey_Clear();
    }

    JonesWeaponWheelOutput output;
    JonesWeaponWheel_Update(&input, &output);

    // Added: hand the frame's pad stick and a release on the other page to the healing page.
    JonesHealthChoiceGame_OfferWheelFrame(rawPadStickX, rawPadStickY,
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
            // Added: a pick or tap while weapons cannot be used (in the air) waits for them to
            // become usable, for at most one second of game time; a newer pick replaces it.
            JonesWeaponPendingKey_Submit(keyId, bWeaponsUsable);
        }
    }

    const bool bOpen = JonesWeaponWheel_IsOpen();
    if ( bOpen && !bWasOpen )
    {
        JonesWeaponWheelGame_bOpenedByPad = owner == JONESWEAPONWHEELDEVICE_PAD; // Added
        JonesWeaponWheelPointer_Reset(&JonesWeaponWheelGame_pointer); // Added
        if ( owner == JONESWEAPONWHEELDEVICE_KEYBOARD )
        {
            JonesWeaponPendingKey_Clear(); // Added: the held Q press now owns the wheel
        }
    }
    if ( !bOpen )
    {
        JonesWeaponWheelGame_bOpenedByPad = false; // Added
    }

    JonesWeaponPendingKey_Update(bBaseAllowed, input.bFocused, bWeaponsUsable);

    JonesWeaponWheelGame_UpdateMovementHold(&input, bWasOpen, bOpen, owner, bOwnerPadActive,
        bOwnerDisconnected, bBaseAllowed);
    JonesWeaponWheelGame_UpdateLookHold(&input, bWasOpen, bOpen, owner, bOwnerKeyActive,
        bOwnerDisconnected, bKeyActive, bBaseAllowed);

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
