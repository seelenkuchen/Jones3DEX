// Added: A push or pull cut short still ends at once and gives the block its collision back.
#include <unity_fixture.h>

#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithPushChain.h>
#include <sith/World/sithThing.h>

#include <std/General/stdKeys.h>

#include "sithAutoMoveTestSupport.h"
#include "sithModernKeyboardTestSupport.h"

#define SITHPUSHCUTSHORTTEST_MAXPUSH 120 // ticks; a push takes about 86

static SithThing* sithPushCutShortTest_pBlock;
static SithThing* sithPushCutShortTest_pPlayer;

TEST_GROUP(sithPushCutShort);

TEST_SETUP(sithPushCutShort)
{
    sithAutoMoveTest_Startup();
    sithPushChain_SetEnabled(0);
    sithPushCutShortTest_pPlayer = sithAutoMoveTest_GetPlayer();
    sithPushCutShortTest_pBlock  = sithAutoMoveTest_AddBlock();
    TEST_ASSERT_EQUAL_INT(0, sithPushChain_IsEnabled());
}

TEST_TEAR_DOWN(sithPushCutShort)
{
    sithAutoMoveTest_Shutdown();
}

// Grabs the block and holds the direction key until the first push or pull runs.
static void sithPushCutShortTest_StartMove(int directionKey)
{
    sithModernKeyboardTest_ReadKey(SITHAUTOMOVETEST_KEY_ACTIVATE, 1);
    sithAutoMoveTest_Tick();
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PUSHPULL_READY, sithPushCutShortTest_pPlayer->moveStatus);

    sithModernKeyboardTest_ReadKey(directionKey, 1);
    for ( int i = 0; i < 5 && !sithAutoMoveTest_IsPushing(); ++i )
    {
        sithAutoMoveTest_Tick();
    }
    TEST_ASSERT_TRUE(sithAutoMoveTest_IsPushing());
}

static void sithPushCutShortTest_ReleaseKeys(int directionKey)
{
    sithModernKeyboardTest_ReadKey(directionKey, 0);
    sithModernKeyboardTest_ReadKey(SITHAUTOMOVETEST_KEY_ACTIVATE, 0);
    sithAutoMoveTest_Ticks(2);
}

TEST(sithPushCutShort, APushCutShortRestoresCollisionAndKeepsPosition)
{
    const int collideType = sithPushCutShortTest_pBlock->collide.type;
    sithPushCutShortTest_StartMove(STDKEY_W);
    sithAutoMoveTest_Ticks(20);
    sithPuppet_FinishForceMove(sithPushCutShortTest_pPlayer, /*bStopTracks=*/1);
    TEST_ASSERT_FALSE(sithAutoMoveTest_IsPushing());
    TEST_ASSERT_EQUAL_INT(SITH_COLLIDE_NONE, sithPushCutShortTest_pBlock->collide.type);

    const rdVector3 pos = sithPushCutShortTest_pBlock->pos;
    sithAutoMoveTest_Tick();
    TEST_ASSERT_EQUAL_INT(collideType, sithPushCutShortTest_pBlock->collide.type);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, pos.x, sithPushCutShortTest_pBlock->pos.x);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, pos.y, sithPushCutShortTest_pBlock->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, pos.z, sithPushCutShortTest_pBlock->pos.z);
}

TEST(sithPushCutShort, APullCutShortRestoresCollisionAndKeepsPosition)
{
    const int collideType = sithPushCutShortTest_pBlock->collide.type;
    sithPushCutShortTest_StartMove(STDKEY_S);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PULLING, sithPushCutShortTest_pPlayer->moveStatus);
    sithAutoMoveTest_Ticks(30); // the block's pull track is on a flat stretch here
    sithPuppet_FinishForceMove(sithPushCutShortTest_pPlayer, /*bStopTracks=*/1);
    TEST_ASSERT_FALSE(sithAutoMoveTest_IsPushing());
    TEST_ASSERT_EQUAL_INT(SITH_COLLIDE_NONE, sithPushCutShortTest_pBlock->collide.type);

    const rdVector3 pos = sithPushCutShortTest_pBlock->pos;
    sithAutoMoveTest_Tick();
    TEST_ASSERT_EQUAL_INT(collideType, sithPushCutShortTest_pBlock->collide.type);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, pos.x, sithPushCutShortTest_pBlock->pos.x);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, pos.y, sithPushCutShortTest_pBlock->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, pos.z, sithPushCutShortTest_pBlock->pos.z);
}

TEST(sithPushCutShort, TheBlockCanBePushedAgainAfterACutShortPush)
{
    sithPushCutShortTest_StartMove(STDKEY_W);
    sithAutoMoveTest_Ticks(20);
    sithPuppet_FinishForceMove(sithPushCutShortTest_pPlayer, /*bStopTracks=*/1);
    sithAutoMoveTest_Tick();
    TEST_ASSERT_EQUAL_INT(SITH_COLLIDE_SPHERE, sithPushCutShortTest_pBlock->collide.type);

    sithPushCutShortTest_ReleaseKeys(STDKEY_W);

    const float startY = sithPushCutShortTest_pBlock->pos.y;
    sithPushCutShortTest_StartMove(STDKEY_W);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCUTSHORTTEST_MAXPUSH));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, sithPushCutShortTest_pBlock->pos.y - startY);
    TEST_ASSERT_EQUAL_INT(SITH_COLLIDE_SPHERE, sithPushCutShortTest_pBlock->collide.type);
}

TEST(sithPushCutShort, ANormalPushStillEndsAt0Point2WithCollisionBack)
{
    const float startY = sithPushCutShortTest_pBlock->pos.y;
    sithPushCutShortTest_StartMove(STDKEY_W);
    TEST_ASSERT_GREATER_THAN_INT(0, sithAutoMoveTest_FinishPush(SITHPUSHCUTSHORTTEST_MAXPUSH));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, sithPushCutShortTest_pBlock->pos.y - startY);
    TEST_ASSERT_EQUAL_INT(SITH_COLLIDE_SPHERE, sithPushCutShortTest_pBlock->collide.type);
}

TEST_GROUP_RUNNER(sithPushCutShort)
{
    RUN_TEST_CASE(sithPushCutShort, APushCutShortRestoresCollisionAndKeepsPosition);
    RUN_TEST_CASE(sithPushCutShort, APullCutShortRestoresCollisionAndKeepsPosition);
    RUN_TEST_CASE(sithPushCutShort, TheBlockCanBePushedAgainAfterACutShortPush);
    RUN_TEST_CASE(sithPushCutShort, ANormalPushStillEndsAt0Point2WithCollisionBack);
}
