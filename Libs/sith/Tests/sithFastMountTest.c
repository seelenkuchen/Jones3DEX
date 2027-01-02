// Added: Faster moves, drawing and putting away: the animation and the time that blocks the next
// action get shorter together, in the real weapon update, script functions and marker callback. The
// recorders below do what the handlers of the game's weapon scripts do.
#include <unity_fixture.h>

#include "sithFasterMovesTestSupport.h"

#include <string.h>

#include <sith/Cog/sithCogExec.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithFasterMoves.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWeapon.h>

#define DRAW_MODE    62 // the mode the weapon scripts play for drawing
#define HOLSTER_MODE SITHPUPPETSUBMODE_HOLSTERWEAPON

// The script functions aren't in a header.
void J3DAPI sithCogFunction_SetMountWait(SithCog* pCog);
void J3DAPI sithCogFunction_Sleep(SithCog* pCog);
void J3DAPI sithCogFunctionThing_PlayMode(SithCog* pCog);

static SithCog sithFastMountTest_cog;
static rdKeyframe sithFastMountTest_keyframe;
static rdKeyframeNode sithFastMountTest_node;
static float sithFastMountTest_secWait; // below zero: the script doesn't set a mount wait
static bool sithFastMountTest_bAnimation;
static int sithFastMountTest_numMessages;
static int sithFastMountTest_numMarkers;

static void PushThingAndRun(void (J3DAPI* pfFunction)(SithCog*), float value, bool bFlex)
{
    sithCogExec_ResetStack(&sithFastMountTest_cog);
    sithCogExec_PushInt(&sithFastMountTest_cog, sithAutoMoveTest_GetPlayer()->idx);
    if ( bFlex )
    {
        sithCogExec_PushFlex(&sithFastMountTest_cog, value);
    }
    else
    {
        sithCogExec_PushInt(&sithFastMountTest_cog, (int)value);
        sithCogExec_PushInt(&sithFastMountTest_cog, 0);
    }
    pfFunction(&sithFastMountTest_cog);
}

static void PlayMode(int mode)
{
    PushThingAndRun(sithCogFunctionThing_PlayMode, (float)mode, false);
}

// The weapon update of this suite is compiled with the script message renamed to this one.
void J3DAPI sithFastMountTest_SendMessage(SithCog* pCog, SithCogMsgType messageType, SithCogSymbolRefType senderType, int senderIdx,
    SithCogSymbolRefType srcType, int srcIdx, int linkId)
{
    (void)pCog; (void)senderType; (void)senderIdx; (void)srcType; (void)srcIdx; (void)linkId;
    if ( messageType != SITHCOG_MSG_SELECTED && messageType != SITHCOG_MSG_DESELECTED )
    {
        return;
    }

    ++sithFastMountTest_numMessages;
    if ( sithFastMountTest_secWait >= 0.0f )
    {
        PushThingAndRun(sithCogFunction_SetMountWait, sithFastMountTest_secWait, true);
    }

    if ( sithFastMountTest_bAnimation )
    {
        PlayMode(messageType == SITHCOG_MSG_SELECTED ? DRAW_MODE : HOLSTER_MODE);
    }
}

// The puppet of this suite is compiled with the marker message renamed to this one. The relic
// scripts sleep for half a second here before they start the hum.
int J3DAPI sithFastMountTest_ThingSendMessageEx(const SithThing* pThing, const SithThing* pSrcThing, SithCogMsgType messageType,
    int param0, int param1, int param2, int param3)
{
    (void)pThing; (void)pSrcThing; (void)messageType; (void)param0; (void)param2; (void)param3;
    if ( param1 == RDKEYMARKER_INVENTORYPULL )
    {
        ++sithFastMountTest_numMarkers;
        sithCogExec_ResetStack(&sithFastMountTest_cog);
        sithCogExec_PushFlex(&sithFastMountTest_cog, 0.5f);
        sithCogFunction_Sleep(&sithFastMountTest_cog);
    }
    return 0;
}

static void SetMode(int mode)
{
    SithPuppetClass* pClass = (SithPuppetClass*)sithAutoMoveTest_GetPlayer()->pPuppetClass;
    for ( size_t i = 0; i < sizeof(pClass->aModes) / sizeof(pClass->aModes[0]); ++i )
    {
        pClass->aModes[i][mode].pKeyframe    = &sithFastMountTest_keyframe;
        pClass->aModes[i][mode].flags        = RDKEYFRAME_NOLOOP | RDKEYFRAME_DISABLE_FADEIN;
        pClass->aModes[i][mode].lowPriority  = 1;
        pClass->aModes[i][mode].highPriority = 2;
    }
}

TEST_GROUP(sithFastMount);

TEST_SETUP(sithFastMount)
{
    sithFasterMovesTest_Startup();
    sithAutoMoveTest_Tick();

    memset(&sithFastMountTest_cog, 0, sizeof(sithFastMountTest_cog));
    memset(&sithFastMountTest_node, 0, sizeof(sithFastMountTest_node));
    memset(&sithFastMountTest_keyframe, 0, sizeof(sithFastMountTest_keyframe));
    sithFastMountTest_cog.flags            = SITHCOG_NOSYNC;
    sithFastMountTest_keyframe.numFrames   = 21;
    sithFastMountTest_keyframe.fps         = 30.0f;
    sithFastMountTest_keyframe.numJoints   = 1;
    sithFastMountTest_keyframe.aNodes      = &sithFastMountTest_node;
    sithFastMountTest_keyframe.numMarkers  = 1;
    sithFastMountTest_keyframe.aMarkerFrames[0] = 5.0f;
    sithFastMountTest_keyframe.aMarkerTypes[0]  = RDKEYMARKER_INVENTORYPULL;
    SetMode(DRAW_MODE);
    SetMode(HOLSTER_MODE);
    sithFastMountTest_secWait     = 0.7f;
    sithFastMountTest_bAnimation  = true;
    sithFastMountTest_numMessages = 0;
    sithFastMountTest_numMarkers  = 0;

    sithInventory_ResetGlobals();
    sithInventory_RegisterType(SITHWEAPON_PISTOL, "pistol", 0.0f, 1.0f, SITHINVENTORY_TYPE_WEAPON, &sithFastMountTest_cog, NULL, NULL);
    sithTime_g_msecGameTime = 10000u;
    sithTime_g_secGameTime  = 10.0f;
    sithWeapon_SetMountWait(0.0f);
    sithWeapon_UpdateActorWeapon(sithAutoMoveTest_GetPlayer()); // ends what an earlier test left
}

TEST_TEAR_DOWN(sithFastMount)
{
    sithInventory_ResetGlobals();
    sithTime_g_msecGameTime = 0u;
    sithTime_g_secGameTime  = 0.0f;
    sithWeapon_SetMountWait(0.0f);
    sithFasterMovesTest_Shutdown();
}

static void Change(bool bDraw)
{
    SithThing* pPlayer = sithAutoMoveTest_GetPlayer();
    if ( bDraw )
    {
        pPlayer->thingInfo.actorInfo.weaponInfo.selectedWeaponID = SITHWEAPON_PISTOL;
    }
    else
    {
        pPlayer->thingInfo.actorInfo.weaponInfo.deselectedWeaponID = SITHWEAPON_PISTOL;
    }

    sithWeapon_UpdateActorWeapon(pPlayer);
    TEST_ASSERT_EQUAL_INT(1, sithFastMountTest_numMessages);
}

static float GetWait(void)
{
    return sithWeapon_GetMountWait() - sithTime_g_secGameTime;
}

#if SITHAUTOMOVETEST_SUPPORTED
#define EXPECTED_SPEED 1.6f
#else
#define EXPECTED_SPEED 1.0f
#endif

TEST(sithFastMount, DrawingShortensTheAnimationAndTheWaitTogether)
{
    Change(true);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.7f / EXPECTED_SPEED, GetWait());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, EXPECTED_SPEED, sithFasterMovesTest_GetTrack(DRAW_MODE)->playbackSpeed);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, sithAutoMoveTest_GetPlayer()->thingInfo.actorInfo.weaponInfo.curWeaponID);

    // The weapon still counts as being drawn until the shorter time is over.
    sithTime_g_secGameTime = 10.0f + 0.69f / EXPECTED_SPEED;
    TEST_ASSERT_TRUE(sithWeapon_IsMountingWeapon(sithAutoMoveTest_GetPlayer()));
    sithTime_g_secGameTime = 10.0f + 0.71f / EXPECTED_SPEED;
    TEST_ASSERT_FALSE(sithWeapon_IsMountingWeapon(sithAutoMoveTest_GetPlayer()));
}

TEST(sithFastMount, PuttingAwayShortensTheAnimationAndTheWaitTogether)
{
    sithFastMountTest_secWait = 1.07f;
    Change(false);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.07f / EXPECTED_SPEED, GetWait());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, EXPECTED_SPEED, sithFasterMovesTest_GetTrack(HOLSTER_MODE)->playbackSpeed);
}

TEST(sithFastMount, OffKeepsBothAsTheScriptSetsThem)
{
    sithFasterMoves_SetEnabled(0);
    Change(true);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.7f, GetWait());
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFasterMovesTest_GetTrack(DRAW_MODE)->playbackSpeed);
}

TEST(sithFastMount, AChangeWithoutAnAnimationKeepsItsTime)
{
    // A thrown grenade: nothing to put away, the script only waits.
    sithFastMountTest_bAnimation = false;
    Change(false);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.7f, GetWait());
}

TEST(sithFastMount, AnOlderWaitIsNotShortened)
{
    sithWeapon_SetMountWait(-1.0f);
    const float secOldWait    = sithWeapon_GetMountWait();
    sithFastMountTest_secWait = -1.0f; // this script sets none
    Change(false);
    TEST_ASSERT_EQUAL_FLOAT(secOldWait, sithWeapon_GetMountWait());
}

TEST(sithFastMount, OtherAnimationsOfAScriptKeepTheirSpeed)
{
    PlayMode(DRAW_MODE);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFasterMovesTest_GetTrack(DRAW_MODE)->playbackSpeed);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, GetWait());

    Change(false);
    PlayMode(DRAW_MODE);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFasterMovesTest_GetTrack(DRAW_MODE)->playbackSpeed);
}

TEST(sithFastMount, AnEnemysChangeKeepsItsSpeed)
{
    SithThing* pPlayer = sithAutoMoveTest_GetPlayer();
    pPlayer->type      = SITH_THING_ACTOR;
    Change(true);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFasterMovesTest_GetTrack(DRAW_MODE)->playbackSpeed);
    pPlayer->type = SITH_THING_PLAYER;
}

TEST(sithFastMount, ASleepInTheMarkerFollowsTheAnimation)
{
    Change(true);
    for ( int i = 0; i < 20 && sithFastMountTest_numMarkers == 0; ++i )
    {
        sithPuppet_UpdatePuppet(sithAutoMoveTest_GetPlayer(), SITHAUTOMOVETEST_TICK);
    }

    TEST_ASSERT_EQUAL_INT(1, sithFastMountTest_numMarkers);
    TEST_ASSERT_EQUAL_INT(SITHCOG_STATUS_SLEEPING, sithFastMountTest_cog.status);
    TEST_ASSERT_INT_WITHIN(1, 10000 + (int)(500.0f / EXPECTED_SPEED), (int)sithFastMountTest_cog.statusParams[0]);

    // Any other sleep keeps its time.
    sithCogExec_ResetStack(&sithFastMountTest_cog);
    sithCogExec_PushFlex(&sithFastMountTest_cog, 0.5f);
    sithCogFunction_Sleep(&sithFastMountTest_cog);
    TEST_ASSERT_EQUAL_INT(10500, (int)sithFastMountTest_cog.statusParams[0]);
}

TEST_GROUP_RUNNER(sithFastMount)
{
    RUN_TEST_CASE(sithFastMount, DrawingShortensTheAnimationAndTheWaitTogether);
    RUN_TEST_CASE(sithFastMount, PuttingAwayShortensTheAnimationAndTheWaitTogether);
    RUN_TEST_CASE(sithFastMount, OffKeepsBothAsTheScriptSetsThem);
    RUN_TEST_CASE(sithFastMount, AChangeWithoutAnAnimationKeepsItsTime);
    RUN_TEST_CASE(sithFastMount, AnOlderWaitIsNotShortened);
    RUN_TEST_CASE(sithFastMount, OtherAnimationsOfAScriptKeepTheirSpeed);
    RUN_TEST_CASE(sithFastMount, AnEnemysChangeKeepsItsSpeed);
    RUN_TEST_CASE(sithFastMount, ASleepInTheMarkerFollowsTheAnimation);
}
