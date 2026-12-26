// Added: the assigned weapon slots' game rules: active gating and mutes, wheel-open assignment,
// presses that began while open, closed-slot draws, the shared wait-in-the-air pick and safety in
// every game state.
#include <unity_fixture.h>

#include <string.h>

#include <Jones3D/Display/JonesConsole.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesWeaponPendingKey.h>
#include <Jones3D/Display/JonesWeaponSlotsGame.h>
#include <Jones3D/Display/JonesWeaponWheel.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Play/jonesCog.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Gameplay/sithWeaponSlots.h>
#include <sith/World/sithWeapon.h>

#include <std/General/stdUtil.h>

TEST_GROUP(JonesWeaponSlotsGame);

SithThing* sithPlayer_g_pLocalPlayerThing;
int sithPlayerControls_g_bCutsceneMode;
SithCameraState sithCamera_g_stateFlags;
int JonesConsole_g_bVisible;
int jonesCog_g_bShowHealthHUD = 1;
float sithTime_g_secGameTime;

static SithThing JonesWeaponSlotsGameTest_playerThing;
static SithPlayer JonesWeaponSlotsGameTest_player;

static bool JonesWeaponSlotsGameTest_bActive;
static JonesWeaponWheelState JonesWeaponSlotsGameTest_wheelState;
static JonesWeaponWheelSnapshot JonesWeaponSlotsGameTest_snapshot;

static bool JonesWeaponSlotsGameTest_bLeftHeld;
static bool JonesWeaponSlotsGameTest_bRightHeld;
static bool JonesWeaponSlotsGameTest_bFocused;
static bool JonesWeaponSlotsGameTest_bHealingPageShown;

static bool JonesWeaponSlotsGameTest_aOwned[128];
static bool JonesWeaponSlotsGameTest_aAvailable[128];
static SithWeaponId JonesWeaponSlotsGameTest_weaponInHand;
static int JonesWeaponSlotsGameTest_bUnableToUseWeapon;

static bool JonesWeaponSlotsGameTest_bOverlaySuppressed;
static bool JonesWeaponSlotsGameTest_bPaused;

static bool JonesWeaponSlotsGameTest_aMuted[SITHCONTROL_MAXFUNCTIONS];
static SithControlFunction JonesWeaponSlotsGameTest_aQueued[32];
static size_t JonesWeaponSlotsGameTest_numQueued;

static const SithWeaponId JonesWeaponSlotsGameTest_aPlaceWeapons[JONESWEAPONWHEEL_NUMPLACES] =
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

bool JonesWeaponWheelGame_IsActive(void)
{
    return JonesWeaponSlotsGameTest_bActive;
}

bool JonesHealthChoiceGame_IsPageShown(void)
{
    return JonesWeaponSlotsGameTest_bHealingPageShown;
}

bool JonesWeaponWheelGame_IsPadActive(void)
{
    return JonesWeaponSlotsGameTest_bActive;
}

const JonesWeaponWheelState* JonesWeaponWheelGame_GetState(void)
{
    return &JonesWeaponSlotsGameTest_wheelState;
}

const JonesWeaponWheelSnapshot* JonesWeaponWheelGame_GetSnapshot(void)
{
    return &JonesWeaponSlotsGameTest_snapshot;
}

SithWeaponId JonesWeaponWheelGame_GetPlaceWeapon(int place)
{
    if ( place < 0 || place >= JONESWEAPONWHEEL_NUMPLACES )
    {
        return SITHWEAPON_NO_WEAPON;
    }
    return JonesWeaponSlotsGameTest_aPlaceWeapons[place];
}

void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut)
{
    pOut->bLeftHeld    = JonesWeaponSlotsGameTest_bLeftHeld;
    pOut->bRightHeld   = JonesWeaponSlotsGameTest_bRightHeld;
    pOut->bHealthHeld  = false;
    pOut->bLighterHeld = false;
    pOut->bFocused     = JonesWeaponSlotsGameTest_bFocused;
}

void J3DAPI sithControl_SetGamepadKeyMuted(SithControlFunction keyId, bool bMuted)
{
    if ( (size_t)keyId < STD_ARRAYLEN(JonesWeaponSlotsGameTest_aMuted) )
    {
        JonesWeaponSlotsGameTest_aMuted[keyId] = bMuted;
    }
}

void J3DAPI sithControl_QueueKeyPress(SithControlFunction keyId)
{
    if ( JonesWeaponSlotsGameTest_numQueued < STD_ARRAYLEN(JonesWeaponSlotsGameTest_aQueued) )
    {
        JonesWeaponSlotsGameTest_aQueued[JonesWeaponSlotsGameTest_numQueued] = keyId;
    }
    ++JonesWeaponSlotsGameTest_numQueued;
}

bool JonesHud_IsOverlaySuppressedByMenu(void)
{
    return JonesWeaponSlotsGameTest_bOverlaySuppressed;
}

int sithTime_IsPaused(void)
{
    return JonesWeaponSlotsGameTest_bPaused ? 1 : 0;
}

int sithWeapon_IsLocalPlayerUnableToUseWeapon(void)
{
    return JonesWeaponSlotsGameTest_bUnableToUseWeapon;
}

float J3DAPI sithInventory_GetInventory(SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesWeaponSlotsGameTest_aOwned)
            && JonesWeaponSlotsGameTest_aOwned[typeId]
        ? 1.0f : 0.0f;
}

int J3DAPI sithInventory_IsInventoryAvailable(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesWeaponSlotsGameTest_aAvailable)
        && JonesWeaponSlotsGameTest_aAvailable[typeId];
}

SithWeaponId J3DAPI sithQuickSelect_GetWeaponInHand(const SithThing* pThing)
{
    (void)pThing;
    return JonesWeaponSlotsGameTest_weaponInHand;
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

static void JonesWeaponSlotsGameTest_ClearQueued(void)
{
    JonesWeaponSlotsGameTest_numQueued = 0;
    memset(JonesWeaponSlotsGameTest_aQueued, 0, sizeof(JonesWeaponSlotsGameTest_aQueued));
}

static void JonesWeaponSlotsGameTest_SetWheelMarked(int place, bool bFound)
{
    memset(&JonesWeaponSlotsGameTest_snapshot, 0, sizeof(JonesWeaponSlotsGameTest_snapshot));
    JonesWeaponSlotsGameTest_wheelState.bOpen = true;
    JonesWeaponSlotsGameTest_wheelState.pointedPlace = place;
    JonesWeaponSlotsGameTest_snapshot.bValid = true;
    JonesWeaponSlotsGameTest_snapshot.pointedPlace = place;
    if ( place >= 0 && place < JONESWEAPONWHEEL_NUMPLACES )
    {
        JonesWeaponSlotsGameTest_snapshot.aPlaces[place].bFound = bFound;
        JonesWeaponSlotsGameTest_snapshot.aPlaces[place].bUsable = bFound;
        JonesWeaponSlotsGameTest_snapshot.aPlaces[place].bDisabled = !bFound;
    }
}

static void JonesWeaponSlotsGameTest_CloseWheel(void)
{
    JonesWeaponSlotsGameTest_wheelState.bOpen = false;
    JonesWeaponSlotsGameTest_wheelState.pointedPlace = -1;
}

static void JonesWeaponSlotsGameTest_Step(void)
{
    JonesWeaponSlotsGame_UpdateFrame();
}

static void JonesWeaponSlotsGameTest_Press(bool bLeft)
{
    if ( bLeft )
    {
        JonesWeaponSlotsGameTest_bLeftHeld = true;
    }
    else
    {
        JonesWeaponSlotsGameTest_bRightHeld = true;
    }
    JonesWeaponSlotsGameTest_Step();
}

static void JonesWeaponSlotsGameTest_Release(bool bLeft)
{
    if ( bLeft )
    {
        JonesWeaponSlotsGameTest_bLeftHeld = false;
    }
    else
    {
        JonesWeaponSlotsGameTest_bRightHeld = false;
    }
    JonesWeaponSlotsGameTest_Step();
}

static void JonesWeaponSlotsGameTest_ResetState(void)
{
    memset(&JonesWeaponSlotsGameTest_playerThing, 0,
        sizeof(JonesWeaponSlotsGameTest_playerThing));
    memset(&JonesWeaponSlotsGameTest_player, 0,
        sizeof(JonesWeaponSlotsGameTest_player));
    JonesWeaponSlotsGameTest_playerThing.type = SITH_THING_PLAYER;
    JonesWeaponSlotsGameTest_playerThing.thingInfo.actorInfo.pPlayer =
        &JonesWeaponSlotsGameTest_player;
    sithPlayer_g_pLocalPlayerThing     = &JonesWeaponSlotsGameTest_playerThing;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithCamera_g_stateFlags            = (SithCameraState)0;
    JonesConsole_g_bVisible            = 0;
    jonesCog_g_bShowHealthHUD          = 1;
    sithTime_g_secGameTime             = 10.0f;

    JonesWeaponSlotsGameTest_bActive       = true;
    JonesWeaponSlotsGameTest_bLeftHeld     = false;
    JonesWeaponSlotsGameTest_bRightHeld    = false;
    JonesWeaponSlotsGameTest_bFocused      = true;
    JonesWeaponSlotsGameTest_bHealingPageShown = false;
    JonesWeaponSlotsGameTest_weaponInHand  = SITHWEAPON_NO_WEAPON;
    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 0;
    JonesWeaponSlotsGameTest_bOverlaySuppressed = false;
    JonesWeaponSlotsGameTest_bPaused       = false;
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesWeaponSlotsGameTest_aOwned); ++i )
    {
        JonesWeaponSlotsGameTest_aOwned[i]     = true;
        JonesWeaponSlotsGameTest_aAvailable[i] = true;
    }
    memset(&JonesWeaponSlotsGameTest_wheelState, 0,
        sizeof(JonesWeaponSlotsGameTest_wheelState));
    JonesWeaponSlotsGameTest_wheelState.pointedPlace = -1;
    memset(&JonesWeaponSlotsGameTest_snapshot, 0,
        sizeof(JonesWeaponSlotsGameTest_snapshot));
    JonesWeaponSlotsGameTest_snapshot.pointedPlace = -1;
    memset(JonesWeaponSlotsGameTest_aMuted, 0, sizeof(JonesWeaponSlotsGameTest_aMuted));
    JonesWeaponSlotsGameTest_ClearQueued();

    sithWeaponSlots_Reset();
    JonesWeaponSlotsGame_Reset();
    JonesWeaponSlotsGameTest_Step();
    JonesWeaponSlotsGameTest_ClearQueued();
}

TEST_SETUP(JonesWeaponSlotsGame)
{
    JonesWeaponSlotsGameTest_ResetState();
}

TEST_TEAR_DOWN(JonesWeaponSlotsGame)
{
    JonesWeaponSlotsGame_Reset();
    sithWeaponSlots_Reset();
    sithPlayer_g_pLocalPlayerThing = NULL;
    JonesConsole_g_bVisible         = 0;
    jonesCog_g_bShowHealthHUD      = 1;
    sithTime_g_secGameTime         = 0.0f;
}

TEST(JonesWeaponSlotsGame, InactiveLeavesBindingsAndControlsUnchanged)
{
    JonesWeaponSlotsGameTest_bActive = true;
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponSlotsGameTest_aMuted[SITHCONTROL_PREVWEAPON]);
    TEST_ASSERT_TRUE(JonesWeaponSlotsGameTest_aMuted[SITHCONTROL_NEXTWEAPON]);

    JonesWeaponSlotsGameTest_bActive = false;
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponSlotsGameTest_aMuted[SITHCONTROL_PREVWEAPON]);
    TEST_ASSERT_FALSE(JonesWeaponSlotsGameTest_aMuted[SITHCONTROL_NEXTWEAPON]);

    // A press while inactive changes nothing and queues nothing.
    JonesWeaponSlotsGameTest_Press(true);
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
}

TEST(JonesWeaponSlotsGame, ActiveMutesBothBindingsEvenWithFreeSlots)
{
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponSlotsGameTest_aMuted[SITHCONTROL_PREVWEAPON]);
    TEST_ASSERT_TRUE(JonesWeaponSlotsGameTest_aMuted[SITHCONTROL_NEXTWEAPON]);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
}

TEST(JonesWeaponSlotsGame, OpenWheelAssignsMarkedFoundWeaponWithoutPickingOrClosing)
{
    JonesWeaponSlotsGameTest_SetWheelMarked(2, true); // Tokarev
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_TOKAREV,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    TEST_ASSERT_TRUE(JonesWeaponSlotsGameTest_wheelState.bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);

    // The weapon in hand is the opening marked place, so no pointing is needed.
    JonesWeaponSlotsGame_Reset();
    JonesWeaponSlotsGameTest_Step();
    sithWeaponSlots_Reset();
    JonesWeaponSlotsGameTest_SetWheelMarked(1, true); // Pistol
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    // A never-found place cannot be assigned, but empty or disabled found ones can.
    JonesWeaponSlotsGame_Reset();
    JonesWeaponSlotsGameTest_Step();
    sithWeaponSlots_Reset();
    JonesWeaponSlotsGameTest_SetWheelMarked(3, false);
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));

    JonesWeaponSlotsGameTest_SetWheelMarked(3, true);
    JonesWeaponSlotsGameTest_snapshot.aPlaces[3].bUsable = false;
    JonesWeaponSlotsGameTest_snapshot.aPlaces[3].bDisabled = true;
    JonesWeaponSlotsGameTest_Release(true);
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
}

TEST(JonesWeaponSlotsGame, AssignMovesTogglesAndReplacesFromTheMarkedPlace)
{
    // Left = pistol, right = shotgun.
    JonesWeaponSlotsGameTest_SetWheelMarked(1, true);
    JonesWeaponSlotsGameTest_Press(true);
    JonesWeaponSlotsGameTest_Release(true);
    JonesWeaponSlotsGameTest_SetWheelMarked(6, true);
    JonesWeaponSlotsGameTest_Press(false);
    JonesWeaponSlotsGameTest_Release(false);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    // Same weapon on the same slot frees it.
    JonesWeaponSlotsGameTest_SetWheelMarked(1, true);
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    JonesWeaponSlotsGameTest_Release(true);

    // A weapon on the other slot moves and frees the other slot.
    JonesWeaponSlotsGameTest_SetWheelMarked(6, true);
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    JonesWeaponSlotsGameTest_Release(true);

    // A different weapon replaces the slot.
    JonesWeaponSlotsGameTest_SetWheelMarked(4, true);
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SIMONOV,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
}

TEST(JonesWeaponSlotsGame, PressBeganWhileOpenDoesNothingAfterClosingUntilReleasedAndPressed)
{
    JonesWeaponSlotsGameTest_SetWheelMarked(1, true); // Pistol on left
    JonesWeaponSlotsGameTest_Press(true);             // also held through close
    JonesWeaponSlotsGameTest_CloseWheel();
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);

    // Still held: no draw.
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);

    // Released and pressed again while closed: draws it.
    JonesWeaponSlotsGameTest_Release(true);
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT2,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
}

TEST(JonesWeaponSlotsGame, ClosedAssignedSlotDrawsThroughTheQueuedSelectKey)
{
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    JonesWeaponSlotsGameTest_CloseWheel();

    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT2,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
    JonesWeaponSlotsGameTest_Release(true);

    // Free slot does nothing.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN); // frees it
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
    JonesWeaponSlotsGameTest_Release(false);

    // Already in hand: puts it away through the toggle key instead.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    JonesWeaponSlotsGameTest_weaponInHand = SITHWEAPON_SHOTGUN;
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
    JonesWeaponSlotsGameTest_Release(false);

    // Not owned (empty).
    JonesWeaponSlotsGameTest_weaponInHand = SITHWEAPON_NO_WEAPON;
    JonesWeaponSlotsGameTest_aOwned[SITHWEAPON_SHOTGUN] = false;
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
    JonesWeaponSlotsGameTest_Release(false);

    // Owned but disabled / unavailable.
    JonesWeaponSlotsGameTest_aOwned[SITHWEAPON_SHOTGUN] = true;
    JonesWeaponSlotsGameTest_aAvailable[SITHWEAPON_SHOTGUN] = false;
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
    JonesWeaponSlotsGameTest_Release(false);

    // The whip goes through the same queued select key, never a quick whip.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_WHIP);
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT1,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
}

TEST(JonesWeaponSlotsGame, ClosedSlotInHandTogglesDrawsAgainAndHandlesWhip)
{
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    JonesWeaponSlotsGameTest_CloseWheel();

    // Draw, then put away, then draw again with the hand mock updated between presses.
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT8,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
    JonesWeaponSlotsGameTest_Release(false);
    JonesWeaponSlotsGameTest_ClearQueued();

    JonesWeaponSlotsGameTest_weaponInHand = SITHWEAPON_SHOTGUN;
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
    JonesWeaponSlotsGameTest_Release(false);
    JonesWeaponSlotsGameTest_ClearQueued();

    JonesWeaponSlotsGameTest_weaponInHand = SITHWEAPON_NO_WEAPON;
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT8,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
    JonesWeaponSlotsGameTest_Release(false);

    // The whip in hand toggles the same way.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_WHIP);
    JonesWeaponSlotsGameTest_weaponInHand = SITHWEAPON_WHIP;
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
    JonesWeaponSlotsGameTest_Release(true);
}

TEST(JonesWeaponSlotsGame, ClosedSlotInHandGuardsWaitInAirAndHoldOnePress)
{
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    JonesWeaponSlotsGameTest_CloseWheel();
    JonesWeaponSlotsGameTest_weaponInHand = SITHWEAPON_SHOTGUN;

    // In hand but unavailable still does nothing.
    JonesWeaponSlotsGameTest_aAvailable[SITHWEAPON_SHOTGUN] = false;
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
    JonesWeaponSlotsGameTest_Release(false);

    // In hand but not owned also does nothing.
    JonesWeaponSlotsGameTest_aAvailable[SITHWEAPON_SHOTGUN] = true;
    JonesWeaponSlotsGameTest_aOwned[SITHWEAPON_SHOTGUN] = false;
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
    JonesWeaponSlotsGameTest_Release(false);

    // In the air the toggle waits and queues once weapons are usable.
    JonesWeaponSlotsGameTest_aOwned[SITHWEAPON_SHOTGUN] = true;
    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 1;
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_Press(false);
    JonesWeaponSlotsGameTest_Release(false);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);

    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 0;
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);

    // Holding the button queues only one toggle.
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_Press(false);
    JonesWeaponSlotsGameTest_Step();
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
    JonesWeaponSlotsGameTest_Release(false);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
}

TEST(JonesWeaponSlotsGame, WaitInAirAndANewPickReplacesTheWaitingOne)
{
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    JonesWeaponSlotsGameTest_CloseWheel();
    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 1;

    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
    JonesWeaponSlotsGameTest_Release(true);

    // A new pick replaces the waiting one.
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
    JonesWeaponSlotsGameTest_Release(false);

    // Becoming usable queues the newer pick once.
    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 0;
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT8,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);

    // A waiting pick drops after one second of game time.
    JonesWeaponSlotsGameTest_ClearQueued();
    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 1;
    JonesWeaponSlotsGameTest_Press(true);
    JonesWeaponSlotsGameTest_Release(true);
    sithTime_g_secGameTime += 1.0f;
    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 0;
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);

    // A new pick from the wheel's path replaces a waiting slot pick too.
    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 1;
    JonesWeaponSlotsGameTest_Press(false);
    JonesWeaponSlotsGameTest_Release(false);
    JonesWeaponPendingKey_Submit(SITHCONTROL_WEAPONTOGGLE, false);
    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 0;
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponSlotsGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponSlotsGameTest_aQueued[0]);
}

TEST(JonesWeaponSlotsGame, SafeWithNoPlayerDeathDisallowedStatesAndFocusLoss)
{
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    JonesWeaponSlotsGameTest_CloseWheel();

    // Closed press in a disallowed state or without focus does nothing.
    const int aDisallowed[] = { 0, 1, 2, 3, 4, 5, 6 };
    for ( size_t i = 0; i < STD_ARRAYLEN(aDisallowed); ++i )
    {
        JonesWeaponSlotsGameTest_ResetState();
        sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
        if ( aDisallowed[i] == 0 )
        {
            sithPlayer_g_pLocalPlayerThing = NULL;
        }
        else if ( aDisallowed[i] == 1 )
        {
            JonesWeaponSlotsGameTest_playerThing.flags |= SITH_TF_DYING;
        }
        else if ( aDisallowed[i] == 2 )
        {
            JonesWeaponSlotsGameTest_bOverlaySuppressed = true;
        }
        else if ( aDisallowed[i] == 3 )
        {
            JonesWeaponSlotsGameTest_bPaused = true;
        }
        else if ( aDisallowed[i] == 4 )
        {
            sithPlayerControls_g_bCutsceneMode = 1;
        }
        else if ( aDisallowed[i] == 5 )
        {
            JonesConsole_g_bVisible = 1;
        }
        else
        {
            JonesWeaponSlotsGameTest_bFocused = false;
        }
        JonesWeaponSlotsGameTest_Press(true);
        TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
        JonesWeaponSlotsGameTest_Release(true);
        TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
    }

    // Assignment is also refused without a live allowed player.
    JonesWeaponSlotsGameTest_ResetState();
    JonesWeaponSlotsGameTest_SetWheelMarked(1, true);
    sithPlayer_g_pLocalPlayerThing = NULL;
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
}

TEST(JonesWeaponSlotsGame, ResetClearsPressStateAndPendingAndUnmutes)
{
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    JonesWeaponSlotsGameTest_CloseWheel();
    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 1;
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);

    JonesWeaponSlotsGame_Reset();
    TEST_ASSERT_FALSE(JonesWeaponSlotsGameTest_aMuted[SITHCONTROL_PREVWEAPON]);
    TEST_ASSERT_FALSE(JonesWeaponSlotsGameTest_aMuted[SITHCONTROL_NEXTWEAPON]);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));

    // The pending pick was dropped.
    JonesWeaponSlotsGameTest_bUnableToUseWeapon = 0;
    JonesWeaponSlotsGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);
}

TEST(JonesWeaponSlotsGame, HealingPageLeavesLeftAndRightAssigningNothing)
{
    JonesWeaponSlotsGameTest_SetWheelMarked(2, true); // Tokarev
    JonesWeaponSlotsGameTest_bHealingPageShown = true;
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    JonesWeaponSlotsGameTest_Release(true);
    JonesWeaponSlotsGameTest_Press(false);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponSlotsGameTest_numQueued);

    // Closing back to the weapon page assigns normally again; the press held over closing
    // still waits for a release first.
    JonesWeaponSlotsGameTest_bHealingPageShown = false;
    JonesWeaponSlotsGameTest_Step();
    JonesWeaponSlotsGameTest_Release(false);
    JonesWeaponSlotsGameTest_Press(true);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_TOKAREV,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
}

TEST_GROUP_RUNNER(JonesWeaponSlotsGame)
{
    RUN_TEST_CASE(JonesWeaponSlotsGame, InactiveLeavesBindingsAndControlsUnchanged);
    RUN_TEST_CASE(JonesWeaponSlotsGame, ActiveMutesBothBindingsEvenWithFreeSlots);
    RUN_TEST_CASE(JonesWeaponSlotsGame,
        OpenWheelAssignsMarkedFoundWeaponWithoutPickingOrClosing);
    RUN_TEST_CASE(JonesWeaponSlotsGame, AssignMovesTogglesAndReplacesFromTheMarkedPlace);
    RUN_TEST_CASE(JonesWeaponSlotsGame,
        PressBeganWhileOpenDoesNothingAfterClosingUntilReleasedAndPressed);
    RUN_TEST_CASE(JonesWeaponSlotsGame, ClosedAssignedSlotDrawsThroughTheQueuedSelectKey);
    RUN_TEST_CASE(JonesWeaponSlotsGame,
        ClosedSlotInHandTogglesDrawsAgainAndHandlesWhip);
    RUN_TEST_CASE(JonesWeaponSlotsGame,
        ClosedSlotInHandGuardsWaitInAirAndHoldOnePress);
    RUN_TEST_CASE(JonesWeaponSlotsGame, WaitInAirAndANewPickReplacesTheWaitingOne);
    RUN_TEST_CASE(JonesWeaponSlotsGame,
        SafeWithNoPlayerDeathDisallowedStatesAndFocusLoss);
    RUN_TEST_CASE(JonesWeaponSlotsGame, ResetClearsPressStateAndPendingAndUnmutes);
    RUN_TEST_CASE(JonesWeaponSlotsGame,
        HealingPageLeavesLeftAndRightAssigningNothing);
}

static void JonesWeaponSlotsGameTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponSlotsGame);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponSlotsGameTest_RunAllTests);
}
