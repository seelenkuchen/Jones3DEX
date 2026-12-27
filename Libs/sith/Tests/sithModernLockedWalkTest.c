// Added: locked walking-pace sidestep through the real key path (ADR-0029, amendment 2026-12-27).
#include <unity_fixture.h>

#include <string.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/World/sithWorld.h>

#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>

#include "sithModernKeyboardTestSupport.h"

TEST_GROUP(sithModernLockedWalk);

#define SITHMODERNLOCKED_TEST_OPTION_OFF 0x04
#define SITHMODERNLOCKED_TEST_OPTION_ON  0x06

static SithWorld sithModernLockedWalkTest_world;
static SithSector sithModernLockedWalkTest_sector;
static SithThing sithModernLockedWalkTest_target;
static SithPlayer sithModernLockedWalkTest_playerInfo;

static void sithModernLockedWalkTest_SetupWorld(bool bWithTarget)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();

    memset(&sithModernLockedWalkTest_world, 0, sizeof(sithModernLockedWalkTest_world));
    memset(&sithModernLockedWalkTest_sector, 0, sizeof(sithModernLockedWalkTest_sector));
    memset(&sithModernLockedWalkTest_target, 0, sizeof(sithModernLockedWalkTest_target));

    sithModernLockedWalkTest_sector.flags = SITH_SECTOR_HASCOLLIDEBOX;
    sithModernLockedWalkTest_sector.collideBox.v0 = (rdVector3){ -10.0f, -10.0f, -10.0f };
    sithModernLockedWalkTest_sector.collideBox.v1 = (rdVector3){ 10.0f, 10.0f, 10.0f };

    sithModernLockedWalkTest_target.type = SITH_THING_ACTOR;
    sithModernLockedWalkTest_target.pos = (rdVector3){ 0.0f, 1.0f, 0.09f };
    sithModernLockedWalkTest_target.pInSector = &sithModernLockedWalkTest_sector;
    sithModernLockedWalkTest_target.collide.type = SITH_COLLIDE_SPHERE;
    sithModernLockedWalkTest_target.collide.size = 0.05f;
    sithModernLockedWalkTest_target.collide.movesize = 0.05f;

    if ( bWithTarget )
    {
        sithModernLockedWalkTest_sector.pFirstThingInSector = &sithModernLockedWalkTest_target;
    }

    sithModernLockedWalkTest_world.numSectors = 1;
    sithModernLockedWalkTest_world.aSectors = &sithModernLockedWalkTest_sector;
    sithWorld_g_pCurrentWorld = &sithModernLockedWalkTest_world;

    pPlayer->pInSector = &sithModernLockedWalkTest_sector;
    pPlayer->idx = 0;
    memset(&sithModernLockedWalkTest_playerInfo, 0, sizeof(sithModernLockedWalkTest_playerInfo));
    sithModernLockedWalkTest_playerInfo.curWeaponID = SITHWEAPON_NO_WEAPON;
    pPlayer->thingInfo.actorInfo.pPlayer = &sithModernLockedWalkTest_playerInfo;

    sithCamera_g_pCurCamera->orient.dvec = (rdVector3){ 0.0f, 0.0f, 0.09f };
    sithCamera_g_pCurCamera->pSector = &sithModernLockedWalkTest_sector;
}

static void sithModernLockedWalkTest_ReleaseKeys(void)
{
    sithModernKeyboardTest_ReadKey(STDKEY_A, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_D, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_F, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
}

TEST_SETUP(sithModernLockedWalk)
{
    sithModernKeyboardTest_Startup();
    sithModernCamera_ResetGlobals();
    sithCollision_ResetGlobals();
    sithCollision_Startup();
}

TEST_TEAR_DOWN(sithModernLockedWalk)
{
    sithModernLockedWalkTest_ReleaseKeys();
    sithWorld_g_pCurrentWorld = NULL;
    sithModernKeyboardTest_ResetStick();
    sithModernKeyboardTest_Shutdown();
    sithCollision_Shutdown();
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernLockedWalk, LockedWalkingKeysSidestepInCompute)
{
    SithModernInput in = { 0 };
    in.x = -0.5f;
    in.y = 0.0f;
    in.mode = SITHMODERNCONTROL_MODE_CAMERA_RELATIVE;
    in.bLocked = true;
    in.bFromKeys = true;

    SithModernOutput out;
    sithModernControls_Compute(&in, &out);
    TEST_ASSERT_TRUE(out.strafeLeft.bPressed);
    TEST_ASSERT_FALSE(out.strafeRight.bPressed);
}

TEST(sithModernLockedWalk, LockedKeysSidestepAtWalkingAndRunningPace)
{
    for ( int withTarget = 0; withTarget <= 1; ++withTarget )
    {
        for ( int dirRight = 0; dirRight <= 1; ++dirRight )
        {
            for ( int pace = 0; pace < 4; ++pace )
            {
                const bool bOptionOn = (pace & 1) == 0;
                const bool bShift = (pace & 2) != 0;
                const bool bRunning = bOptionOn ? !bShift : bShift;

                sithModernKeyboardTest_ResetWorld();
                sithModernLockedWalkTest_SetupWorld(withTarget != 0);
                SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
                sithControl_SetModernKeyboardStyle(true);
                sithControl_g_controlOptions = bOptionOn
                    ? SITHMODERNLOCKED_TEST_OPTION_ON
                    : SITHMODERNLOCKED_TEST_OPTION_OFF;

                sithModernKeyboardTest_ReadKey(STDKEY_F, 1);
                sithModernControls_Update(pPlayer, 0.01f);
                TEST_ASSERT_TRUE(sithModernControls_IsLockActive());
                if ( withTarget )
                {
                    TEST_ASSERT_EQUAL_PTR(&sithModernLockedWalkTest_target,
                        sithModernControls_GetLockedTarget());
                }
                else
                {
                    TEST_ASSERT_NULL(sithModernControls_GetLockedTarget());
                }

                if ( bShift )
                {
                    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
                }

                const int key = dirRight ? STDKEY_D : STDKEY_A;
                sithModernKeyboardTest_ReadKey(key, 1);
                sithModernControls_Update(pPlayer, 0.01f);

                const int expectedLeft = dirRight ? 0 : 1;
                const int expectedRight = dirRight ? 1 : 0;
                TEST_ASSERT_EQUAL_INT(expectedLeft, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
                TEST_ASSERT_EQUAL_INT(expectedRight, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
                TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
                TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
                (void)bRunning;

                sithModernLockedWalkTest_ReleaseKeys();
                sithModernControls_Update(pPlayer, 0.01f);
            }
        }
    }
}

TEST(sithModernLockedWalk, StickAtHalfDoesNotSidestep)
{
    SithModernInput in = { 0 };
    in.x = 0.5f;
    in.y = 0.0f;
    in.cameraYaw = 0.0f;
    in.playerYaw = 0.0f;
    in.mode = SITHMODERNCONTROL_MODE_CAMERA_RELATIVE;
    in.bLocked = true;
    in.bHasLockTarget = true;

    SithModernOutput out;
    sithModernControls_Compute(&in, &out);
    TEST_ASSERT_FALSE(out.strafeLeft.bPressed);
    TEST_ASSERT_FALSE(out.strafeRight.bPressed);

    in.x = 0.6f;
    sithModernControls_Compute(&in, &out);
    TEST_ASSERT_TRUE(out.strafeRight.bPressed);
}

#else
TEST(sithModernLockedWalk, LockedWalkStepsAreOffInNonQolBuild)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithModernLockedWalkTest_SetupWorld(true);
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNLOCKED_TEST_OPTION_ON;

    sithModernKeyboardTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    sithModernKeyboardTest_ReadKey(STDKEY_A, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
}
#endif

TEST_GROUP_RUNNER(sithModernLockedWalk)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithModernLockedWalk, LockedKeysSidestepAtWalkingAndRunningPace);
    RUN_TEST_CASE(sithModernLockedWalk, StickAtHalfDoesNotSidestep);
    RUN_TEST_CASE(sithModernLockedWalk, LockedWalkingKeysSidestepInCompute);
#else
    RUN_TEST_CASE(sithModernLockedWalk, LockedWalkStepsAreOffInNonQolBuild);
#endif
}
