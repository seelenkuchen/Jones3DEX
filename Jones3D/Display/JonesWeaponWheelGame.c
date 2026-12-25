// Added: the weapon wheel's game connection; see JonesWeaponWheelGame.h. It reads the live pad
// once per rendered frame, passes the player's twelve places and the game's allowed state to the
// pure state machine and turns the one action into a queued key press (waiting up to one second
// of game time while weapons cannot be used, such as in the air). The mute and the left-stick
// movement hold follow the feature's active state; an open wheel asks the fixed tick for slow
// motion, and a close while the stick is still pushed keeps the left stick held until the stick
// is centred or 400 ms of real time pass.
#include "JonesWeaponWheelGame.h"

#include <Jones3D/Display/JonesWeaponWheelCount.h> // Added: the stack-count rule

#include <Jones3D/Display/JonesConsole.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Main/JonesFixedTick.h>
#include <Jones3D/Play/jonesCog.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWeapon.h>

#include <std/General/stdConfig.h>
#include <std/General/stdControl.h>

#include <string.h>

#define JONESWEAPONWHEEL_SLOWMOTION_SCALE 0.25f
#define JONESWEAPONWHEEL_PENDING_SECONDS  1.0f
#define JONESWEAPONWHEEL_POSTCLOSE_MOVE_THRESHOLD 0.3f
#define JONESWEAPONWHEEL_POSTCLOSE_MOVE_MS        400u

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
static bool JonesWeaponWheelGame_bPending;
static SithControlFunction JonesWeaponWheelGame_pendingKey;
static float JonesWeaponWheelGame_secPendingDeadline;
static bool JonesWeaponWheelGame_bLastButtonHeld;
// Added: keeps the left-stick movement hold after closing while the stick is still pushed.
static bool JonesWeaponWheelGame_bPostCloseMoveHold;
static uint32_t JonesWeaponWheelGame_msecPostCloseMoveStart;
// Added: the widget snapshot, refreshed while open and kept through the closing fade.
static JonesWeaponWheelSnapshot JonesWeaponWheelGame_snapshot;
#ifdef J3D_TEST
static int JonesWeaponWheelGame_activeForTest = -1;
#endif

static void JonesWeaponWheelGame_ClearPending(void)
{
    JonesWeaponWheelGame_bPending         = false;
    JonesWeaponWheelGame_pendingKey       = (SithControlFunction)0;
    JonesWeaponWheelGame_secPendingDeadline = 0.0f;
}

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

// Added: the drawing widget asks this to make its images ahead.
bool JonesWeaponWheelGame_IsActive(void)
{
#ifdef J3D_TEST
    if ( JonesWeaponWheelGame_activeForTest >= 0 )
    {
        return JonesWeaponWheelGame_activeForTest != 0;
    }
#endif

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

#ifdef J3D_TEST
// Added: test surface for the widget tests.
void JonesWeaponWheelGame_SetActiveForTest(bool bUse, bool bActive)
{
    JonesWeaponWheelGame_activeForTest = bUse ? (bActive ? 1 : 0) : -1;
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

static SithThing* JonesWeaponWheelGame_LivePlayer(void)
{
    SithThing* pThing = sithPlayer_g_pLocalPlayerThing;
    if ( !pThing
        || pThing->type != SITH_THING_PLAYER
        || !pThing->thingInfo.actorInfo.pPlayer
        || (pThing->flags & (SITH_TF_DYING | SITH_TF_DESTROYED)) != 0 )
    {
        return NULL;
    }

    return pThing;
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

static bool JonesWeaponWheelGame_IsBaseAllowed(const SithThing* pThing)
{
    if ( !pThing )
    {
        return false;
    }

    if ( sithPlayerControls_g_bCutsceneMode
        || (sithCamera_g_stateFlags & SITHCAMERA_STATE_CUTSCENE) != 0 )
    {
        return false;
    }

    if ( JonesHud_IsOverlaySuppressedByMenu() || sithTime_IsPaused() )
    {
        return false;
    }

    if ( jonesCog_g_bShowHealthHUD == 0 )
    {
        return false;
    }

    if ( JonesConsole_g_bVisible )
    {
        return false;
    }

    if ( pThing->thingInfo.actorInfo.bControlsDisabled != 0
        || (pThing->thingInfo.actorInfo.flags & SITH_AF_CONTROLSDISABLED) != 0 )
    {
        return false;
    }

    return (pThing->moveInfo.physics.flags & (SITH_PF_JEEP | SITH_PF_RAFT | SITH_PF_MINECAR)) == 0;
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
    JonesWeaponWheelGame_ClearPending();
    JonesWeaponWheelGame_bLastButtonHeld     = false;
    JonesWeaponWheelGame_bPostCloseMoveHold  = false;
    JonesWeaponWheelGame_msecPostCloseMoveStart = 0u;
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

void JonesWeaponWheelGame_UpdateFrame(void)
{
    if ( !JonesWeaponWheelGame_IsActive() )
    {
        JonesWeaponWheelGame_Reset();
        return;
    }

    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, true);

    JonesWeaponWheelInput input;
    memset(&input, 0, sizeof(input));
    JonesWeaponWheelInput_Read(&input);

    SithThing* pLivePlayer  = JonesWeaponWheelGame_LivePlayer();
    SithThing* pPlayerThing = JonesWeaponWheelGame_PlayerThing();
    JonesWeaponWheelGame_FillPlaces(&input, pPlayerThing);

    const bool bBaseAllowed = JonesWeaponWheelGame_IsBaseAllowed(pLivePlayer);
    const bool bWeaponsUsable = pLivePlayer
        ? (sithWeapon_IsLocalPlayerUnableToUseWeapon() == 0)
        : false;
    const bool bInAir = pLivePlayer
        ? JonesWeaponWheelGame_IsInAir(pLivePlayer->moveStatus)
        : false;
    const bool bWasOpen = JonesWeaponWheel_IsOpen();

    // Added: opening needs weapons usable or Indy in the air; once open a jump does not close it.
    input.bAllowed = bBaseAllowed && (bWasOpen || bWeaponsUsable || bInAir);

    const bool bNewPress = input.bButtonHeld && !JonesWeaponWheelGame_bLastButtonHeld;
    JonesWeaponWheelGame_bLastButtonHeld = input.bButtonHeld;
    if ( bNewPress )
    {
        JonesWeaponWheelGame_ClearPending();
    }

    if ( !bBaseAllowed || !input.bFocused )
    {
        JonesWeaponWheelGame_ClearPending();
    }

    JonesWeaponWheelOutput output;
    JonesWeaponWheel_Update(&input, &output);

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
            if ( bWeaponsUsable )
            {
                sithControl_QueueKeyPress(keyId);
            }
            else
            {
                // Added: a pick or tap while weapons cannot be used (in the air) waits for them
                // to become usable, for at most one second of game time.
                JonesWeaponWheelGame_bPending           = true;
                JonesWeaponWheelGame_pendingKey         = keyId;
                JonesWeaponWheelGame_secPendingDeadline = sithTime_g_secGameTime
                    + JONESWEAPONWHEEL_PENDING_SECONDS;
            }
        }
    }

    if ( JonesWeaponWheelGame_bPending )
    {
        if ( !bBaseAllowed
            || !input.bFocused
            || sithTime_g_secGameTime >= JonesWeaponWheelGame_secPendingDeadline )
        {
            JonesWeaponWheelGame_ClearPending();
        }
        else if ( bWeaponsUsable )
        {
            sithControl_QueueKeyPress(JonesWeaponWheelGame_pendingKey);
            JonesWeaponWheelGame_ClearPending();
        }
    }

    const bool bOpen = JonesWeaponWheel_IsOpen();

    // Added: a close while the stick is still pushed keeps the left-stick movement held until
    // the stick has been below 0.3 once or 400 ms of real time have passed, so Indy does not run
    // off when the draw button is let go. A close for any other reason (not allowed, focus lost)
    // releases it at once; Reset and the inactive path release it through Reset.
    if ( bOpen )
    {
        JonesWeaponWheelGame_bPostCloseMoveHold     = false;
        JonesWeaponWheelGame_msecPostCloseMoveStart = 0u;
    }
    else if ( JonesWeaponWheelGame_bPostCloseMoveHold )
    {
        if ( !bBaseAllowed
            || !input.bFocused
            || JonesWeaponWheelGame_IsStickBelowCloseThreshold(&input)
            || (uint32_t)(input.msecNow - JonesWeaponWheelGame_msecPostCloseMoveStart)
                >= JONESWEAPONWHEEL_POSTCLOSE_MOVE_MS )
        {
            JonesWeaponWheelGame_bPostCloseMoveHold = false;
        }
    }
    else if ( bWasOpen
        && bBaseAllowed
        && input.bFocused
        && !JonesWeaponWheelGame_IsStickBelowCloseThreshold(&input) )
    {
        JonesWeaponWheelGame_bPostCloseMoveHold     = true;
        JonesWeaponWheelGame_msecPostCloseMoveStart = input.msecNow;
    }

    JonesWeaponWheelGame_SetMovementHeld(bOpen || JonesWeaponWheelGame_bPostCloseMoveHold);
    if ( bOpen && JonesWeaponWheelGame_bSlowMotion )
    {
        JonesFixedTick_RequestTimeScale(JONESWEAPONWHEEL_SLOWMOTION_SCALE);
    }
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
