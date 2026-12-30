// Added: the shared stubs, recorded state and test helpers for the weapon wheel's keyboard and
// mouse tests; see JonesWeaponWheelKeyboardTestSupport.h.
#include "JonesWeaponWheelKeyboardTestSupport.h"

#include <unity_fixture.h>

#include <Jones3D/Display/JonesConsole.h>
#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesWeaponSlotsGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Main/JonesFixedTick.h>
#include <Jones3D/Play/jonesCog.h>

#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWeapon.h>

#include <std/General/stdConfig.h>
#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>

#include <math.h>
#include <string.h>

SithThing*      sithPlayer_g_pLocalPlayerThing;
int             sithPlayerControls_g_bCutsceneMode;
SithCameraState sithCamera_g_stateFlags;
int             JonesConsole_g_bVisible;
int             jonesCog_g_bShowHealthHUD = 1;
float           sithTime_g_secGameTime;

SithThing JonesWeaponWheelKeyboardTest_playerThing;
static SithPlayer JonesWeaponWheelKeyboardTest_player;

uint32_t JonesWeaponWheelKeyboardTest_msecNow;
bool     JonesWeaponWheelKeyboardTest_bPadHeld;
bool     JonesWeaponWheelKeyboardTest_bQHeld;
bool     JonesWeaponWheelKeyboardTest_bHealthKeyHeld;
bool     JonesWeaponWheelKeyboardTest_bSetButtonHeld;
int      JonesWeaponWheelKeyboardTest_pageSteps;
float    JonesWeaponWheelKeyboardTest_stickX;
float    JonesWeaponWheelKeyboardTest_stickY;
double   JonesWeaponWheelKeyboardTest_mouseDeltaX;
double   JonesWeaponWheelKeyboardTest_mouseDeltaY;
bool     JonesWeaponWheelKeyboardTest_bFocused;
size_t   JonesWeaponWheelKeyboardTest_numReadCalls;
size_t   JonesWeaponWheelKeyboardTest_numInputResets;

bool   JonesWeaponWheelKeyboardTest_bModernGamepad;
bool   JonesWeaponWheelKeyboardTest_bModernKeyboard;
bool   JonesWeaponWheelKeyboardTest_bQBound;
bool   JonesWeaponWheelKeyboardTest_bFixedTick;
size_t JonesWeaponWheelKeyboardTest_numJoysticks;

bool JonesWeaponWheelKeyboardTest_bOverlaySuppressed;
bool JonesWeaponWheelKeyboardTest_bPaused;
int  JonesWeaponWheelKeyboardTest_bUnableToUseWeapon;

bool         JonesWeaponWheelKeyboardTest_bOwned[128];
bool         JonesWeaponWheelKeyboardTest_bAvailable[128];
float        JonesWeaponWheelKeyboardTest_amounts[128];
bool         JonesWeaponWheelKeyboardTest_bHealthCarried[128];
bool         JonesWeaponWheelKeyboardTest_bHealthUsable[128];
SithWeaponId JonesWeaponWheelKeyboardTest_weaponInHand;

SithControlFunction JonesWeaponWheelKeyboardTest_aQueued[32];
size_t              JonesWeaponWheelKeyboardTest_numQueued;

bool   JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_MAXFUNCTIONS];
bool   JonesWeaponWheelKeyboardTest_aDeviceMuted[SITHCONTROL_DEVICE_COUNT][SITHCONTROL_MAXFUNCTIONS];
bool   JonesWeaponWheelKeyboardTest_bLookHeld;
size_t JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls;
size_t JonesWeaponWheelKeyboardTest_numTimeScaleCalls;

bool JonesWeaponWheelKeyboardTest_aAxisHeld[STDCONTROL_MAX_AXES];

bool JonesWeaponWheelKeyboardTest_bConfigStarted;
bool JonesWeaponWheelKeyboardTest_bConfigEnabled;
bool JonesWeaponWheelKeyboardTest_bConfigSlowMotion;

void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut)
{
    ++JonesWeaponWheelKeyboardTest_numReadCalls;
    pOut->msecNow        = JonesWeaponWheelKeyboardTest_msecNow;
    pOut->bButtonHeld    = JonesWeaponWheelKeyboardTest_bPadHeld;
    pOut->bKeyHeld       = JonesWeaponWheelKeyboardTest_bQHeld;
    pOut->bHealthKeyHeld = JonesWeaponWheelKeyboardTest_bHealthKeyHeld;
    pOut->bSetButtonHeld = JonesWeaponWheelKeyboardTest_bSetButtonHeld;
    pOut->pageSteps      = JonesWeaponWheelKeyboardTest_pageSteps;
    pOut->stickX         = JonesWeaponWheelKeyboardTest_stickX;
    pOut->stickY         = JonesWeaponWheelKeyboardTest_stickY;
    pOut->mouseDeltaX    = JonesWeaponWheelKeyboardTest_mouseDeltaX;
    pOut->mouseDeltaY    = JonesWeaponWheelKeyboardTest_mouseDeltaY;
    pOut->bFocused       = JonesWeaponWheelKeyboardTest_bFocused;
    // The reader reports motion since the last read, so the next read sees only new motion.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 0.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 0.0;
    JonesWeaponWheelKeyboardTest_pageSteps   = 0;
}

void JonesWeaponWheelInput_Reset(void)
{
    ++JonesWeaponWheelKeyboardTest_numInputResets;
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 0.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 0.0;
    JonesWeaponWheelKeyboardTest_pageSteps   = 0;
}

void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut)
{
    pOut->bLeftHeld    = false;
    pOut->bRightHeld   = false;
    pOut->bHealthHeld  = false;
    pOut->bLighterHeld = false;
    pOut->bFocused     = JonesWeaponWheelKeyboardTest_bFocused;
}

bool JonesHud_IsOverlaySuppressedByMenu(void)
{
    return JonesWeaponWheelKeyboardTest_bOverlaySuppressed;
}

int sithTime_IsPaused(void)
{
    return JonesWeaponWheelKeyboardTest_bPaused ? 1 : 0;
}

bool J3DAPI sithControl_IsModernGamepadStyle(void)
{
    return JonesWeaponWheelKeyboardTest_bModernGamepad;
}

bool J3DAPI sithControl_IsModernKeyboardStyle(void)
{
    return JonesWeaponWheelKeyboardTest_bModernKeyboard;
}

bool J3DAPI sithControl_IsKeyboardKeyBound(size_t controlId)
{
    return controlId == STDKEY_Q && JonesWeaponWheelKeyboardTest_bQBound;
}

bool JonesFixedTick_IsEnabled(void)
{
    return JonesWeaponWheelKeyboardTest_bFixedTick;
}

size_t stdControl_GetNumJoysticks(void)
{
    return JonesWeaponWheelKeyboardTest_numJoysticks;
}

void stdControl_SetAxisHeld(size_t axisId, bool bHeld)
{
    const size_t aid = STDCONTROL_GETAID(axisId);
    if ( aid < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_aAxisHeld) )
    {
        JonesWeaponWheelKeyboardTest_aAxisHeld[aid] = bHeld;
    }
}

void JonesFixedTick_RequestTimeScale(float scale)
{
    (void)scale;
    ++JonesWeaponWheelKeyboardTest_numTimeScaleCalls;
}

void J3DAPI sithControl_SetDeviceKeyMuted(SithControlFunction keyId,
    SithControlDevice device, bool bMuted)
{
    if ( (size_t)keyId < SITHCONTROL_MAXFUNCTIONS
        && (size_t)device < SITHCONTROL_DEVICE_COUNT )
    {
        JonesWeaponWheelKeyboardTest_aDeviceMuted[device][keyId] = bMuted;
        if ( device == SITHCONTROL_DEVICE_GAMEPAD )
        {
            JonesWeaponWheelKeyboardTest_aMuted[keyId] = bMuted;
        }
    }
}

void J3DAPI sithControl_SetGamepadKeyMuted(SithControlFunction keyId, bool bMuted)
{
    sithControl_SetDeviceKeyMuted(keyId, SITHCONTROL_DEVICE_GAMEPAD, bMuted);
}

void J3DAPI sithControl_QueueKeyPress(SithControlFunction keyId)
{
    if ( JonesWeaponWheelKeyboardTest_numQueued
        < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_aQueued) )
    {
        JonesWeaponWheelKeyboardTest_aQueued[JonesWeaponWheelKeyboardTest_numQueued] = keyId;
    }
    ++JonesWeaponWheelKeyboardTest_numQueued;
}

void J3DAPI sithModernCamera_HoldLook(bool bHold)
{
    JonesWeaponWheelKeyboardTest_bLookHeld = bHold;
    if ( bHold )
    {
        ++JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls;
    }
}

int sithWeapon_IsLocalPlayerUnableToUseWeapon(void)
{
    return JonesWeaponWheelKeyboardTest_bUnableToUseWeapon;
}

float J3DAPI sithInventory_GetInventory(SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_bOwned)
            && JonesWeaponWheelKeyboardTest_bOwned[typeId]
        ? JonesWeaponWheelKeyboardTest_amounts[typeId] : 0.0f;
}

int J3DAPI sithInventory_IsInventoryAvailable(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_bAvailable)
        && JonesWeaponWheelKeyboardTest_bAvailable[typeId];
}

SithWeaponId J3DAPI sithQuickSelect_GetWeaponInHand(const SithThing* pThing)
{
    (void)pThing;
    return JonesWeaponWheelKeyboardTest_weaponInHand;
}

SithWeaponId J3DAPI sithQuickSelect_GetDrawWeapon(const SithThing* pThing)
{
    (void)pThing;
    return JonesWeaponWheelKeyboardTest_weaponInHand;
}

bool J3DAPI sithQuickSelect_CarriesHealthItem(SithThing* pThing, int itemId)
{
    (void)pThing;
    return itemId >= 0 && itemId < (int)STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_bHealthCarried)
        && JonesWeaponWheelKeyboardTest_bHealthCarried[itemId];
}

bool J3DAPI sithQuickSelect_CanUseHealthItemNow(SithThing* pThing, int itemId)
{
    if ( itemId == SITHHEALTHCHOICE_POISONKIT
        && (itemId >= 0 && itemId < (int)STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_bHealthUsable))
        && !(pThing && (pThing->thingInfo.actorInfo.flags & SITH_AF_POISONED) != 0) )
    {
        return false;
    }
    return itemId >= 0 && itemId < (int)STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_bHealthUsable)
        && JonesWeaponWheelKeyboardTest_bHealthUsable[itemId];
}

SithControlFunction J3DAPI sithWeapon_GetControlKeyForWeapon(SithWeaponId weaponID)
{
    switch ( weaponID )
    {
        case SITHWEAPON_FISTS:      return SITHCONTROL_WSELECT0;
        case SITHWEAPON_WHIP:       return SITHCONTROL_WSELECT1;
        case SITHWEAPON_PISTOL:     return SITHCONTROL_WSELECT2;
        case SITHWEAPON_TOKAREV:    return SITHCONTROL_WSELECT3;
        case SITHWEAPON_MAUSER:     return SITHCONTROL_WSELECT4;
        case SITHWEAPON_SIMONOV:    return SITHCONTROL_WSELECT5;
        case SITHWEAPON_MACHETE:    return SITHCONTROL_WSELECT6;
        case SITHWEAPON_SUBMACHINE: return SITHCONTROL_WSELECT7;
        case SITHWEAPON_SHOTGUN:    return SITHCONTROL_WSELECT8;
        case SITHWEAPON_BAZOOKA:    return SITHCONTROL_WSELECT9;
        case SITHWEAPON_GRENADE:    return SITHCONTROL_WSELECT10;
        case SITHWEAPON_SATCHEL:    return SITHCONTROL_WSELECT11;
        default:                    return (SithControlFunction)-1;
    }
}

bool stdConfig_HasStarted(void)
{
    return JonesWeaponWheelKeyboardTest_bConfigStarted;
}

bool J3DAPI stdConfig_GetBool(const char* pKey, bool bDefaultValue)
{
    if ( strcmp(pKey, JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL) == 0 )
    {
        return JonesWeaponWheelKeyboardTest_bConfigEnabled;
    }
    if ( strcmp(pKey, JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION) == 0 )
    {
        return JonesWeaponWheelKeyboardTest_bConfigSlowMotion;
    }
    return bDefaultValue;
}

bool J3DAPI stdConfig_SetBool(const char* pKey, bool bValue)
{
    (void)pKey;
    (void)bValue;
    return true;
}

void JonesWeaponWheelKeyboardTest_ClearRecording(void)
{
    JonesWeaponWheelKeyboardTest_numReadCalls         = 0;
    JonesWeaponWheelKeyboardTest_numInputResets       = 0;
    JonesWeaponWheelKeyboardTest_numQueued            = 0;
    memset(JonesWeaponWheelKeyboardTest_aQueued, 0,
        sizeof(JonesWeaponWheelKeyboardTest_aQueued));
    memset(JonesWeaponWheelKeyboardTest_aMuted, 0,
        sizeof(JonesWeaponWheelKeyboardTest_aMuted));
    memset(JonesWeaponWheelKeyboardTest_aDeviceMuted, 0,
        sizeof(JonesWeaponWheelKeyboardTest_aDeviceMuted));
    JonesWeaponWheelKeyboardTest_bLookHeld            = false;
    JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls = 0;
    JonesWeaponWheelKeyboardTest_numTimeScaleCalls    = 0;
}

bool JonesWeaponWheelKeyboardTest_AnyAxisHeld(void)
{
    for ( size_t aid = 0; aid < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_aAxisHeld); ++aid )
    {
        if ( JonesWeaponWheelKeyboardTest_aAxisHeld[aid] )
        {
            return true;
        }
    }
    return false;
}

void JonesWeaponWheelKeyboardTest_Step(void)
{
    JonesWeaponWheelGame_UpdateFrame();
}

void JonesWeaponWheelKeyboardTest_StepAll(void)
{
    JonesWeaponWheelGame_UpdateFrame();
    JonesWeaponSlotsGame_UpdateFrame();
    JonesHealthChoiceGame_UpdateFrame();
}

#ifdef J3D_QOL_IMPROVEMENTS
void JonesWeaponWheelKeyboardTest_SetPadPoint(int place)
{
    const float radians = (float)place * 30.0f * 3.14159265358979323846f / 180.0f;
    JonesWeaponWheelKeyboardTest_stickX = sinf(radians);
    JonesWeaponWheelKeyboardTest_stickY = cosf(radians);
}
#endif

void JonesWeaponWheelKeyboardTest_SetupActive(void)
{
    memset(&JonesWeaponWheelKeyboardTest_playerThing, 0,
        sizeof(JonesWeaponWheelKeyboardTest_playerThing));
    memset(&JonesWeaponWheelKeyboardTest_player, 0,
        sizeof(JonesWeaponWheelKeyboardTest_player));
    JonesWeaponWheelKeyboardTest_playerThing.type = SITH_THING_PLAYER;
    JonesWeaponWheelKeyboardTest_playerThing.thingInfo.actorInfo.pPlayer =
        &JonesWeaponWheelKeyboardTest_player;
    sithPlayer_g_pLocalPlayerThing     = &JonesWeaponWheelKeyboardTest_playerThing;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithCamera_g_stateFlags            = (SithCameraState)0;
    JonesConsole_g_bVisible            = 0;
    jonesCog_g_bShowHealthHUD          = 1;
    sithTime_g_secGameTime             = 10.0f;

    JonesWeaponWheelKeyboardTest_bModernGamepad     = false;
    JonesWeaponWheelKeyboardTest_bModernKeyboard    = true;
    JonesWeaponWheelKeyboardTest_bQBound            = false;
    JonesWeaponWheelKeyboardTest_bFixedTick         = true;
    JonesWeaponWheelKeyboardTest_numJoysticks       = 0;
    JonesWeaponWheelKeyboardTest_bOverlaySuppressed = false;
    JonesWeaponWheelKeyboardTest_bPaused            = false;
    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelKeyboardTest_weaponInHand       = SITHWEAPON_NO_WEAPON;
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_bOwned); ++i )
    {
        JonesWeaponWheelKeyboardTest_bOwned[i]         = true;
        JonesWeaponWheelKeyboardTest_bAvailable[i]     = true;
        JonesWeaponWheelKeyboardTest_amounts[i]        = 1.0f;
        JonesWeaponWheelKeyboardTest_bHealthCarried[i] = true;
        JonesWeaponWheelKeyboardTest_bHealthUsable[i]  = true;
    }

    JonesWeaponWheelKeyboardTest_msecNow      = 1000u;
    JonesWeaponWheelKeyboardTest_bPadHeld        = false;
    JonesWeaponWheelKeyboardTest_bQHeld          = false;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld  = false;
    JonesWeaponWheelKeyboardTest_bSetButtonHeld  = false;
    JonesWeaponWheelKeyboardTest_pageSteps       = 0;
    JonesWeaponWheelKeyboardTest_stickX          = 0.0f;
    JonesWeaponWheelKeyboardTest_stickY       = 0.0f;
    JonesWeaponWheelKeyboardTest_mouseDeltaX  = 0.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY  = 0.0;
    JonesWeaponWheelKeyboardTest_bFocused     = true;
    memset(JonesWeaponWheelKeyboardTest_aAxisHeld, 0,
        sizeof(JonesWeaponWheelKeyboardTest_aAxisHeld));

    JonesWeaponWheelKeyboardTest_bConfigStarted     = false;
    JonesWeaponWheelKeyboardTest_bConfigEnabled     = true;
    JonesWeaponWheelKeyboardTest_bConfigSlowMotion  = true;
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    sithHealthChoice_Reset();
    JonesWeaponWheelGame_Reset();
    JonesWeaponWheelKeyboardTest_ClearRecording();

    // Clears the state machine's release latch and starts the reader baseline.
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ClearRecording();
}

#ifdef J3D_QOL_IMPROVEMENTS
void JonesWeaponWheelKeyboardTest_OpenWithQ(uint32_t msecOpen)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecOpen - JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelKeyboardTest_msecNow = msecOpen;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
}

void JonesWeaponWheelKeyboardTest_ReleaseQ(uint32_t msecNow)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecNow;
    JonesWeaponWheelKeyboardTest_bQHeld  = false;
    JonesWeaponWheelKeyboardTest_Step();
}
#endif
