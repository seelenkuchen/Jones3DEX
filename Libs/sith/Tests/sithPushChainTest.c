// Added: Keep pushing blocks (gameplay.keepPushing), driven through the real player controls, block
// animation and puppet.
#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <sith/Cog/sithCog.h>
#include <sith/Cog/sithCogExec.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithPushChain.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithThing.h>

#include <std/General/stdKeys.h>

#include "sithAutoMoveTestSupport.h"
#include "sithModernKeyboardTestSupport.h"

#define SITHPUSHCHAINTEST_MAXPUSH 120 // ticks; a push takes about 86

static SithThing* sithPushChainTest_pBlock;
static SithThing* sithPushChainTest_pPlayer;
static int sithPushChainTest_numScriptTicks;
static SithCog sithPushChainTest_sleepingCog;
static SithCogScript sithPushChainTest_sleepingScript;

// The script function; its header only declares the registration.
void J3DAPI sithCogFunctionThing_TeleportThing(SithCog* pCog);

TEST_GROUP(sithPushChain);

TEST_SETUP(sithPushChain)
{
    sithAutoMoveTest_Startup();
    sithPushChainTest_pPlayer        = sithAutoMoveTest_GetPlayer();
    sithPushChainTest_pBlock         = sithAutoMoveTest_AddBlock();
    sithPushChainTest_numScriptTicks = 0;
}

TEST_TEAR_DOWN(sithPushChain)
{
    sithAutoMoveTest_Shutdown();
}

// Grabs the block and holds the direction key until the first push or pull runs.
static void sithPushChainTest_StartPush(int directionKey)
{
    sithModernKeyboardTest_ReadKey(SITHAUTOMOVETEST_KEY_ACTIVATE, 1);
    sithAutoMoveTest_Tick();
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PUSHPULL_READY, sithPushChainTest_pPlayer->moveStatus);

    sithModernKeyboardTest_ReadKey(directionKey, 1);
    for ( int i = 0; i < 5 && !sithAutoMoveTest_IsPushing(); ++i )
    {
        sithAutoMoveTest_Tick();
    }
    TEST_ASSERT_TRUE(sithAutoMoveTest_IsPushing());
}

// Ticks until the next push runs; returns how many, or -1.
static int sithPushChainTest_TicksToNextPush(int maxTicks)
{
    for ( int i = 1; i <= maxTicks; ++i )
    {
        sithAutoMoveTest_Tick();
        if ( sithAutoMoveTest_IsPushing() )
        {
            return i;
        }
    }
    return -1;
}

static void sithPushChainTest_AssertLetGo(void)
{
    TEST_ASSERT_EQUAL_INT(-1, sithPushChainTest_TicksToNextPush(100));
    TEST_ASSERT_NOT_EQUAL(SITHPLAYERMOVE_PUSHPULL_READY, sithPushChainTest_pPlayer->moveStatus);
    TEST_ASSERT_FALSE(sithPushChain_IsWaiting());
    TEST_ASSERT_EQUAL_INT(0, sithAutoMoveTest_GetCommentCount());
}

#if SITHAUTOMOVETEST_SUPPORTED
TEST(sithPushChain, HeldKeysPushAgainAtOnceAndEveryPushHasTheSameLength)
{
    const float startY = sithPushChainTest_pBlock->pos.y;
    sithPushChainTest_StartPush(STDKEY_W);
    const int numTicks = sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH);
    TEST_ASSERT_GREATER_THAN_INT(0, numTicks);
    const float firstPush = sithPushChainTest_pBlock->pos.y - startY;
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, firstPush);

    for ( int i = 2; i <= 3; ++i )
    {
        const float pushStart = sithPushChainTest_pBlock->pos.y;
        TEST_ASSERT_INT_WITHIN(1, 2, sithPushChainTest_TicksToNextPush(10));
        TEST_ASSERT_INT_WITHIN(1, numTicks, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, firstPush, sithPushChainTest_pBlock->pos.y - pushStart);
    }
    TEST_ASSERT_EQUAL_INT(0, sithAutoMoveTest_GetCommentCount());
}

TEST(sithPushChain, HeldKeysPullAgain)
{
    const float startY = sithPushChainTest_pBlock->pos.y;
    sithPushChainTest_StartPush(STDKEY_S);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PULLING, sithPushChainTest_pPlayer->moveStatus);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    TEST_ASSERT_GREATER_THAN_INT(0, sithPushChainTest_TicksToNextPush(10));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PULLING, sithPushChainTest_pPlayer->moveStatus);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    TEST_ASSERT_FLOAT_WITHIN(0.02f, -0.4f, sithPushChainTest_pBlock->pos.y - startY);
}

TEST(sithPushChain, TheStickKeepsPushing)
{
    sithModernKeyboardTest_ReadKey(SITHAUTOMOVETEST_KEY_ACTIVATE, 1);
    sithAutoMoveTest_Tick();
    sithAutoMoveTest_SetStick(0.0f, -0.5f);
    TEST_ASSERT_GREATER_THAN_INT(0, sithPushChainTest_TicksToNextPush(5));
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    TEST_ASSERT_GREATER_THAN_INT(0, sithPushChainTest_TicksToNextPush(10));

    sithAutoMoveTest_SetStick(0.0f, 0.0f);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    sithPushChainTest_AssertLetGo();
}

// Releasing either key for a single tick in the middle of a push: that push finishes, then he lets go.
static void sithPushChainTest_CheckRelease(int keyId)
{
    const float startY = sithPushChainTest_pBlock->pos.y;
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_Ticks(20);
    sithModernKeyboardTest_ReadKey(keyId, 0);
    sithAutoMoveTest_Tick();
    sithModernKeyboardTest_ReadKey(keyId, 1);
    TEST_ASSERT_TRUE(sithAutoMoveTest_IsPushing());

    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    sithPushChainTest_AssertLetGo();
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, sithPushChainTest_pBlock->pos.y - startY);
}

TEST(sithPushChain, ReleasingActivateDuringAPushFinishesItAndLetsGo)
{
    sithPushChainTest_CheckRelease(SITHAUTOMOVETEST_KEY_ACTIVATE);
}

TEST(sithPushChain, ReleasingTheDirectionDuringAPushFinishesItAndLetsGo)
{
    sithPushChainTest_CheckRelease(STDKEY_W);
}

TEST(sithPushChain, ChangingFromPushToPullEndsTheChain)
{
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_Ticks(20);
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    sithPushChainTest_AssertLetGo();
}

TEST(sithPushChain, ABlockedWayEndsItWithoutAWordUntilActivateIsPressedAnew)
{
    // Room for one push: the block's middle ends at about 0.291, 0.1 before the wall.
    sithAutoMoveTest_AddWall(0.39f, (SithSurfaceFlag)0);
    sithPushChainTest_StartPush(STDKEY_W);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    sithPushChainTest_AssertLetGo();

    // A new press grabs again, and now he says that it doesn't move.
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernKeyboardTest_ReadKey(SITHAUTOMOVETEST_KEY_ACTIVATE, 0);
    sithAutoMoveTest_Ticks(2);
    sithModernKeyboardTest_ReadKey(SITHAUTOMOVETEST_KEY_ACTIVATE, 1);
    sithAutoMoveTest_Tick();
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PUSHPULL_READY, sithPushChainTest_pPlayer->moveStatus);
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    sithAutoMoveTest_Tick();
    TEST_ASSERT_EQUAL_INT(1, sithAutoMoveTest_GetCommentCount());
}

TEST(sithPushChain, AWeaponInHandEndsIt)
{
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_Ticks(20);
    sithAutoMoveTest_SetWeapon(1);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    TEST_ASSERT_EQUAL_INT(-1, sithPushChainTest_TicksToNextPush(20));
}

// What a level script of this push does, in the script part of the tick the push ended in.
typedef void (*SithPushChainTestScript)(void);
static SithPushChainTestScript sithPushChainTest_pfScript;

static void sithPushChainTest_RunScriptAfterPush(void)
{
    if ( sithPushChainTest_numScriptTicks == 0 && !sithAutoMoveTest_IsPushing() )
    {
        sithPushChainTest_pfScript();
        sithPushChainTest_numScriptTicks = 1;
    }
}

static void sithPushChainTest_CheckScriptEndsChain(SithPushChainTestScript pfNewScript)
{
    sithPushChainTest_StartPush(STDKEY_W);
    sithPushChainTest_pfScript = pfNewScript;
    sithAutoMoveTest_SetScripts(sithPushChainTest_RunScriptAfterPush);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    TEST_ASSERT_EQUAL_INT(1, sithPushChainTest_numScriptTicks);
    sithPushChainTest_AssertLetGo();
}

static void sithPushChainTest_LockBlock(void)
{
    sithPushChainTest_pBlock->flags &= ~SITH_TF_MOVABLE;
}

static void sithPushChainTest_MoveBlock(void)
{
    sithPushChainTest_pBlock->pos.x += 0.005f;
}

static void sithPushChainTest_ReplaceBlock(void)
{
    ++sithPushChainTest_pBlock->signature;
}

static void sithPushChainTest_StartCutscene(void)
{
    sithCamera_g_stateFlags |= SITHCAMERA_STATE_CUTSCENE;
    sithPlayerControls_g_bCutsceneMode = 1;
}

static void sithPushChainTest_DisableControls(void)
{
    sithPushChainTest_pPlayer->thingInfo.actorInfo.flags |= SITH_AF_CONTROLSDISABLED;
}

TEST(sithPushChain, AScriptThatLocksTheBlockEndsIt)
{
    sithPushChainTest_CheckScriptEndsChain(sithPushChainTest_LockBlock);
}

TEST(sithPushChain, AScriptThatMovesTheBlockEndsIt)
{
    sithPushChainTest_CheckScriptEndsChain(sithPushChainTest_MoveBlock);
}

TEST(sithPushChain, ADestroyedBlockEndsIt)
{
    sithPushChainTest_CheckScriptEndsChain(sithPushChainTest_ReplaceBlock);
}

TEST(sithPushChain, ACutsceneEndsIt)
{
    sithPushChainTest_CheckScriptEndsChain(sithPushChainTest_StartCutscene);
}

TEST(sithPushChain, DisabledControlsEndIt)
{
    sithPushChainTest_CheckScriptEndsChain(sithPushChainTest_DisableControls);
}

// The push itself keeps the cutscene mode on, so a cutscene inside it shows only in the camera state.
TEST(sithPushChain, ACutsceneDuringThePushEndsIt)
{
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_Ticks(20);
    sithCamera_g_stateFlags |= SITHCAMERA_STATE_CUTSCENE;
    sithAutoMoveTest_Tick();
    sithCamera_g_stateFlags &= ~SITHCAMERA_STATE_CUTSCENE;
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    sithPushChainTest_AssertLetGo();
}

static void sithPushChainTest_SinkBlock(void)
{
    if ( !sithAutoMoveTest_IsPushing() )
    {
        sithPushChainTest_pBlock->attach.flags = 0;
        sithPushChainTest_pBlock->pos.z       -= 0.0002f * (float)(++sithPushChainTest_numScriptTicks);
    }
}

TEST(sithPushChain, ABlockThatStartsToFallEndsIt)
{
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_SetScripts(sithPushChainTest_SinkBlock);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    sithPushChainTest_AssertLetGo();
}

static void sithPushChainTest_DetachBlock(void)
{
    sithPushChainTest_pBlock->attach.flags = 0;
}

TEST(sithPushChain, ABlockWithoutFloorContactWaitsToShowWhetherItFalls)
{
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_SetScripts(sithPushChainTest_DetachBlock);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    TEST_ASSERT_GREATER_THAN_INT(0, sithPushChainTest_TicksToNextPush(10));
}

static void sithPushChainTest_StartSleepingScript(void)
{
    sithPushChainTest_sleepingCog.status = SITHCOG_STATUS_SLEEPING;
    sithCog_LinkCogToSurface(&sithPushChainTest_sleepingCog, sithAutoMoveTest_GetFloor(), 0, SITHTHING_TYPEMASK(SITH_THING_COG));
}

static void sithPushChainTest_SetUpSleepingScript(void)
{
    memset(&sithPushChainTest_sleepingCog, 0, sizeof(sithPushChainTest_sleepingCog));
    memset(&sithPushChainTest_sleepingScript, 0, sizeof(sithPushChainTest_sleepingScript));
    sithPushChainTest_sleepingScript.numHandlers      = 1;
    sithPushChainTest_sleepingScript.aHandlers[0].type = SITHCOG_MSG_ENTERED;
    sithPushChainTest_sleepingCog.pScript             = &sithPushChainTest_sleepingScript;
    sithPushChainTest_pfScript                        = sithPushChainTest_StartSleepingScript;
}

// A script that sleeps before it locks the block: he waits for it, standing, and doesn't turn or walk.
TEST(sithPushChain, WaitsForASleepingFloorScript)
{
    sithPushChainTest_SetUpSleepingScript();
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_SetScripts(sithPushChainTest_RunScriptAfterPush);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));

    TEST_ASSERT_EQUAL_INT(-1, sithPushChainTest_TicksToNextPush(30));
    TEST_ASSERT_TRUE(sithPushChain_IsWaiting());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PUSHPULL_READY, sithPushChainTest_pPlayer->moveStatus);
    TEST_ASSERT_NOT_NULL(sithPuppet_GetModeTrack(sithPushChainTest_pPlayer, SITHPUPPETSUBMODE_STAND));

    sithPushChainTest_sleepingCog.status = SITHCOG_STATUS_STOPPED;
    TEST_ASSERT_EQUAL_INT(1, sithPushChainTest_TicksToNextPush(5));
    sithCog_ResetGlobals();
}

TEST(sithPushChain, AScriptThatNeverStopsDelaysItByTheOldPauseOnly)
{
    sithPushChainTest_SetUpSleepingScript();
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_SetScripts(sithPushChainTest_RunScriptAfterPush);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    TEST_ASSERT_INT_WITHIN(2, 71, sithPushChainTest_TicksToNextPush(100)); // 1.4 s
    sithCog_ResetGlobals();
}

// Brings Indy into the wait between two pushes.
static void sithPushChainTest_ReachWait(void)
{
    sithPushChainTest_SetUpSleepingScript();
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_SetScripts(sithPushChainTest_RunScriptAfterPush);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    sithAutoMoveTest_Ticks(3);
    TEST_ASSERT_TRUE(sithPushChain_IsWaiting());
    sithCog_ResetGlobals();
}

TEST(sithPushChain, ReleasingWhileWaitingLetsGo)
{
    sithPushChainTest_ReachWait();
    sithModernKeyboardTest_ReadKey(SITHAUTOMOVETEST_KEY_ACTIVATE, 0);
    sithAutoMoveTest_Tick();
    TEST_ASSERT_FALSE(sithPushChain_IsWaiting());
    TEST_ASSERT_NOT_EQUAL(SITHPLAYERMOVE_PUSHPULL_READY, sithPushChainTest_pPlayer->moveStatus);
}

TEST(sithPushChain, ASaveWhileWaitingLeavesHimStanding)
{
    sithPushChainTest_ReachWait();
    sithPushChain_PrepareSave(sithPushChainTest_pPlayer);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, sithPushChainTest_pPlayer->moveStatus);
    sithPushChainTest_AssertLetGo();
}

TEST(sithPushChain, ATeleportEndsIt)
{
    sithPushChainTest_ReachWait();

    // The script's TeleportThing(player, target); the player is the world's only thing, so both.
    SithCog teleportCog;
    memset(&teleportCog, 0, sizeof(teleportCog));
    teleportCog.flags = SITHCOG_NOSYNC;
    sithCogExec_PushInt(&teleportCog, sithPushChainTest_pPlayer->idx);
    sithCogExec_PushInt(&teleportCog, sithPushChainTest_pPlayer->idx);
    sithCogFunctionThing_TeleportThing(&teleportCog);
    TEST_ASSERT_FALSE(sithPushChain_IsWaiting());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, sithPushChainTest_pPlayer->moveStatus);
}

TEST(sithPushChain, ASaveDuringAPushChangesNothing)
{
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_Ticks(20);
    sithPushChain_PrepareSave(sithPushChainTest_pPlayer);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PUSHING, sithPushChainTest_pPlayer->moveStatus);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    TEST_ASSERT_GREATER_THAN_INT(0, sithPushChainTest_TicksToNextPush(10));
}

// As in the ship level: something in Indy's way ends his push, and the block's animation stays where it
// was. He lets go at once instead of waiting for a block that is never done.
TEST(sithPushChain, APushCutShortEndsItAtOnce)
{
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_Ticks(20);
    sithPuppet_FinishForceMove(sithPushChainTest_pPlayer, /*bStopTracks=*/1);
    TEST_ASSERT_FALSE(sithAutoMoveTest_IsPushing());

    sithAutoMoveTest_Tick();
    TEST_ASSERT_EQUAL_INT(SITH_COLLIDE_SPHERE, sithPushChainTest_pBlock->collide.type);
    TEST_ASSERT_FALSE(sithPushChain_IsWaiting());
    TEST_ASSERT_NOT_EQUAL(SITHPLAYERMOVE_PUSHPULL_READY, sithPushChainTest_pPlayer->moveStatus);
    sithPushChainTest_AssertLetGo();
}

// The latest a normal push lets the block be done: on the animation's last frame, in the tick after
// Indy's move ended. The chain goes on, but only after that tick's scripts have run.
TEST(sithPushChain, ABlockDoneOnTheLastFrameStillGetsATickForItsScripts)
{
    sithAutoMoveTest_SetPushFrames(SITHAUTOMOVETEST_BLOCKFRAME);
    sithPushChainTest_StartPush(STDKEY_W);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    TEST_ASSERT_EQUAL_INT(SITH_COLLIDE_NONE, sithPushChainTest_pBlock->collide.type);
    TEST_ASSERT_EQUAL_INT(2, sithPushChainTest_TicksToNextPush(10));
}

// The controls' reset stands for a level or save load: the restored push finishes and he lets go.
TEST(sithPushChain, ALoadDropsTheChain)
{
    sithPushChainTest_StartPush(STDKEY_W);
    sithAutoMoveTest_Ticks(20);
    sithPlayerControls_Reset();
    sithPlayerControls_g_bCutsceneMode = 1; // a save restores it
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    sithAutoMoveTest_Tick();
    TEST_ASSERT_FALSE(sithPushChain_IsWaiting());
}

TEST(sithPushChain, DeathEndsIt)
{
    sithPushChainTest_ReachWait();
    sithPushChainTest_pPlayer->flags |= SITH_TF_DYING;
    sithPushChain_Update(sithPushChainTest_pPlayer, SITHAUTOMOVETEST_TICK);
    TEST_ASSERT_FALSE(sithPushChain_IsWaiting());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, sithPushChainTest_pPlayer->moveStatus);
}

TEST(sithPushChain, APauseWhileWaitingEndsIt)
{
    sithPushChainTest_ReachWait();
    sithTime_g_bPaused = 1;
    sithAutoMoveTest_Tick();
    sithTime_g_bPaused = 0;
    sithPushChainTest_AssertLetGo();
}
#endif // SITHAUTOMOVETEST_SUPPORTED

// Option off, and in a build without the option whatever the setter says: one push per press of
// Activate, as before.
TEST(sithPushChain, WithTheOptionOffHePushesOncePerPress)
{
    sithPushChain_SetEnabled(SITHAUTOMOVETEST_SUPPORTED ? 0 : 1);
    TEST_ASSERT_EQUAL_INT(0, sithPushChain_IsEnabled());

    const float startY = sithPushChainTest_pBlock->pos.y;
    sithPushChainTest_StartPush(STDKEY_W);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCHAINTEST_MAXPUSH));
    sithPushChainTest_AssertLetGo();
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, sithPushChainTest_pBlock->pos.y - startY);

    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernKeyboardTest_ReadKey(SITHAUTOMOVETEST_KEY_ACTIVATE, 0);
    sithAutoMoveTest_Ticks(2);
    sithPushChainTest_StartPush(STDKEY_W);
}

TEST_GROUP_RUNNER(sithPushChain)
{
#if SITHAUTOMOVETEST_SUPPORTED
    RUN_TEST_CASE(sithPushChain, HeldKeysPushAgainAtOnceAndEveryPushHasTheSameLength);
    RUN_TEST_CASE(sithPushChain, HeldKeysPullAgain);
    RUN_TEST_CASE(sithPushChain, TheStickKeepsPushing);
    RUN_TEST_CASE(sithPushChain, ReleasingActivateDuringAPushFinishesItAndLetsGo);
    RUN_TEST_CASE(sithPushChain, ReleasingTheDirectionDuringAPushFinishesItAndLetsGo);
    RUN_TEST_CASE(sithPushChain, ChangingFromPushToPullEndsTheChain);
    RUN_TEST_CASE(sithPushChain, ABlockedWayEndsItWithoutAWordUntilActivateIsPressedAnew);
    RUN_TEST_CASE(sithPushChain, AWeaponInHandEndsIt);
    RUN_TEST_CASE(sithPushChain, AScriptThatLocksTheBlockEndsIt);
    RUN_TEST_CASE(sithPushChain, AScriptThatMovesTheBlockEndsIt);
    RUN_TEST_CASE(sithPushChain, ADestroyedBlockEndsIt);
    RUN_TEST_CASE(sithPushChain, ACutsceneEndsIt);
    RUN_TEST_CASE(sithPushChain, DisabledControlsEndIt);
    RUN_TEST_CASE(sithPushChain, ACutsceneDuringThePushEndsIt);
    RUN_TEST_CASE(sithPushChain, ABlockThatStartsToFallEndsIt);
    RUN_TEST_CASE(sithPushChain, ABlockWithoutFloorContactWaitsToShowWhetherItFalls);
    RUN_TEST_CASE(sithPushChain, WaitsForASleepingFloorScript);
    RUN_TEST_CASE(sithPushChain, AScriptThatNeverStopsDelaysItByTheOldPauseOnly);
    RUN_TEST_CASE(sithPushChain, ReleasingWhileWaitingLetsGo);
    RUN_TEST_CASE(sithPushChain, ASaveWhileWaitingLeavesHimStanding);
    RUN_TEST_CASE(sithPushChain, ATeleportEndsIt);
    RUN_TEST_CASE(sithPushChain, ASaveDuringAPushChangesNothing);
    RUN_TEST_CASE(sithPushChain, APushCutShortEndsItAtOnce);
    RUN_TEST_CASE(sithPushChain, ABlockDoneOnTheLastFrameStillGetsATickForItsScripts);
    RUN_TEST_CASE(sithPushChain, ALoadDropsTheChain);
    RUN_TEST_CASE(sithPushChain, DeathEndsIt);
    RUN_TEST_CASE(sithPushChain, APauseWhileWaitingEndsIt);
#endif
    RUN_TEST_CASE(sithPushChain, WithTheOptionOffHePushesOncePerPress);
}
