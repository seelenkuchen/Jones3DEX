// Added: regression tests for the Use repeat guard across a save load, restart or level change.
// The synthetic scene is the same one sithInteractionTest.c uses; it lives in this file so the
// interaction suite stays under the line limit.
#include <unity_fixture.h>

#include <string.h>

#include <rdroid/Math/rdVector.h>
#include <sith/Cog/sithCog.h>
#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWeapon.h>
#include <sith/World/sithWorld.h>
#include <std/General/std.h>
#include <std/General/stdUtil.h>
#include <std/General/stdControl.h>
#include <std/Null/stdControlNull.h>

static SithWorld sithInteractionResetTest_world;
static SithSector sithInteractionResetTest_sector;
static SithSurface sithInteractionResetTest_surface;
static int sithInteractionResetTest_aFaceVertices[4];
static rdVector3 sithInteractionResetTest_aVertices[4];
static SithThing sithInteractionResetTest_aThings[2];
static SithPlayer sithInteractionResetTest_player;
static SithCog sithInteractionResetTest_cog;
static SithCogScript sithInteractionResetTest_script;
static tHostServices sithInteractionResetTest_hostServices;
static tHostServices* sithInteractionResetTest_pSavedHostServices;
static SithWorld* sithInteractionResetTest_pSavedWorld;
static SithThing* sithInteractionResetTest_pSavedLocalPlayer;
static int sithInteractionResetTest_numAsserts;

static int sithInteractionResetTest_bSavedFixedStep;
static uint32_t sithInteractionResetTest_savedFrameTime;
static float sithInteractionResetTest_savedFrameTimeFlex;
static float sithInteractionResetTest_savedFps;
static uint32_t sithInteractionResetTest_savedMsecGameTime;
static float sithInteractionResetTest_savedSecGameTime;
static float sithInteractionResetTest_savedSecRenderGameTime;
static uint32_t sithInteractionResetTest_savedClockTime;
static uint32_t sithInteractionResetTest_savedActivateTime;

#define PLAYER (&sithInteractionResetTest_aThings[0])
#define COG (&sithInteractionResetTest_aThings[1])

TEST_GROUP(sithInteractionReset);

static int J3DAPI sithInteractionResetTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI sithInteractionResetTest_RecordAssert(const char* pText, const char* pFile,
    int line)
{
    (void)pText;
    (void)pFile;
    (void)line;
    ++sithInteractionResetTest_numAsserts;
}

static void sithInteractionResetTest_InitThing(SithThing* pThing, int idx, SithThingType type,
    const rdVector3* pPos)
{
    STD_ZEROMEM(pThing, sizeof(*pThing));
    pThing->idx       = idx;
    pThing->type      = type;
    pThing->controlType = SITH_CT_PLAYER;
    pThing->moveType  = SITH_MT_PHYSICS;
    pThing->pos       = *pPos;
    pThing->pInSector = &sithInteractionResetTest_sector;
    pThing->collide.type = SITH_COLLIDE_SPHERE;
    pThing->collide.size = 0.05f;
    pThing->collide.movesize = 0.05f;
    pThing->orient.rvec = (rdVector3){ 1.0f, 0.0f, 0.0f };
    pThing->orient.lvec = (rdVector3){ 0.0f, 1.0f, 0.0f };
    pThing->orient.uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
    pThing->pNextThingInSector = NULL;
}

static void sithInteractionResetTest_ResetScene(void)
{
    STD_ZEROMEM(&sithInteractionResetTest_world, sizeof(sithInteractionResetTest_world));
    STD_ZEROMEM(&sithInteractionResetTest_sector, sizeof(sithInteractionResetTest_sector));
    STD_ZEROMEM(&sithInteractionResetTest_surface, sizeof(sithInteractionResetTest_surface));
    STD_ZEROMEM(sithInteractionResetTest_aThings, sizeof(sithInteractionResetTest_aThings));
    STD_ZEROMEM(&sithInteractionResetTest_player, sizeof(sithInteractionResetTest_player));

    sithInteractionResetTest_aVertices[0] = (rdVector3){ -0.2f, 0.06f, -0.2f };
    sithInteractionResetTest_aVertices[1] = (rdVector3){  0.2f, 0.06f, -0.2f };
    sithInteractionResetTest_aVertices[2] = (rdVector3){  0.2f, 0.06f,  0.2f };
    sithInteractionResetTest_aVertices[3] = (rdVector3){ -0.2f, 0.06f,  0.2f };
    for ( int i = 0; i < 4; ++i )
    {
        sithInteractionResetTest_aFaceVertices[i] = i;
    }

    sithInteractionResetTest_world.aThings     = sithInteractionResetTest_aThings;
    sithInteractionResetTest_world.numThings   = STD_ARRAYLEN(sithInteractionResetTest_aThings);
    sithInteractionResetTest_world.aSectors    = &sithInteractionResetTest_sector;
    sithInteractionResetTest_world.numSectors  = 1;
    sithInteractionResetTest_world.aVertices   = sithInteractionResetTest_aVertices;
    sithInteractionResetTest_world.numVertices = STD_ARRAYLEN(sithInteractionResetTest_aVertices);

    sithInteractionResetTest_sector.pFirstSurface = &sithInteractionResetTest_surface;
    sithInteractionResetTest_sector.numSurfaces   = 1;
    sithInteractionResetTest_sector.pFirstThingInSector = NULL;

    sithInteractionResetTest_surface.pSector = &sithInteractionResetTest_sector;
    sithInteractionResetTest_surface.flags   = SITH_SURFACE_COGLINKED | SITH_SURFACE_COLLISION;
    sithInteractionResetTest_surface.face.numVertices = 4;
    sithInteractionResetTest_surface.face.aVertices   = sithInteractionResetTest_aFaceVertices;
    sithInteractionResetTest_surface.face.normal      = (rdVector3){ 0.0f, -1.0f, 0.0f };

    const rdVector3 zeroPos = { 0.0f, 0.0f, 0.0f };
    const rdVector3 frontPos = { 0.0f, 0.06f, 0.0f };
    sithInteractionResetTest_InitThing(PLAYER, 0, SITH_THING_PLAYER, &zeroPos);
    sithInteractionResetTest_InitThing(COG, 1, SITH_THING_COG, &frontPos);

    STD_ZEROMEM(&sithInteractionResetTest_cog, sizeof(sithInteractionResetTest_cog));
    STD_ZEROMEM(&sithInteractionResetTest_script, sizeof(sithInteractionResetTest_script));
    sithInteractionResetTest_cog.pScript = &sithInteractionResetTest_script;
    sithInteractionResetTest_script.numHandlers = 1;
    sithInteractionResetTest_script.aHandlers[0].type = SITHCOG_MSG_ACTIVATE;
    STD_STRCPY(sithInteractionResetTest_cog.aName, "reset_test_cog");

    PLAYER->moveStatus = SITHPLAYERMOVE_STILL;
    PLAYER->thingInfo.actorInfo.pPlayer = &sithInteractionResetTest_player;
    PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID = SITHWEAPON_NOWEAPONSELECTED;
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_NO_WEAPON;
    sithInteractionResetTest_player.curWeaponID = SITHWEAPON_NO_WEAPON;
    sithInteractionResetTest_player.curItemID   = 0;

    COG->flags = SITH_TF_COGLINKED;
    COG->pCog  = &sithInteractionResetTest_cog;

    sithWorld_g_pCurrentWorld      = &sithInteractionResetTest_world;
    sithPlayer_g_pLocalPlayerThing = PLAYER;
    sithPlayer_g_playerNum         = 0;
    sithPlayer_g_numPlayers        = 1;
    sithPlayer_g_aPlayers[0].pThing = PLAYER;

    sithTime_g_bFixedStep     = 0;
    sithTime_g_clockTime      = 1000u;
    sithTime_g_msecGameTime   = 1000u;
    sithTime_g_secGameTime    = 10.0f;
    sithTime_g_bPaused        = 0;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithPlayerActions_msecCurActivateTime = 0;

    sithCog_LinkCogToSurface(&sithInteractionResetTest_cog, &sithInteractionResetTest_surface, 1,
        SITHTHING_TYPEMASK(SITH_THING_PLAYER));
}

TEST_SETUP(sithInteractionReset)
{
    sithInteractionResetTest_bSavedFixedStep         = sithTime_g_bFixedStep;
    sithInteractionResetTest_savedFrameTime         = sithTime_g_frameTime;
    sithInteractionResetTest_savedFrameTimeFlex     = sithTime_g_frameTimeFlex;
    sithInteractionResetTest_savedFps               = sithTime_g_fps;
    sithInteractionResetTest_savedMsecGameTime      = sithTime_g_msecGameTime;
    sithInteractionResetTest_savedSecGameTime       = sithTime_g_secGameTime;
    sithInteractionResetTest_savedSecRenderGameTime = sithTime_g_secRenderGameTime;
    sithInteractionResetTest_savedClockTime         = sithTime_g_clockTime;
    sithInteractionResetTest_savedActivateTime      = sithPlayerActions_msecCurActivateTime;

    STD_ZEROMEM(&sithInteractionResetTest_hostServices, sizeof(sithInteractionResetTest_hostServices));
    sithInteractionResetTest_hostServices.pStatusPrint  = sithInteractionResetTest_Print;
    sithInteractionResetTest_hostServices.pMessagePrint = sithInteractionResetTest_Print;
    sithInteractionResetTest_hostServices.pWarningPrint = sithInteractionResetTest_Print;
    sithInteractionResetTest_hostServices.pErrorPrint   = sithInteractionResetTest_Print;
    sithInteractionResetTest_hostServices.pDebugPrint   = sithInteractionResetTest_Print;
    sithInteractionResetTest_hostServices.pAssert       = sithInteractionResetTest_RecordAssert;

    sithInteractionResetTest_pSavedHostServices = sith_g_pHS;
    sithInteractionResetTest_pSavedWorld        = sithWorld_g_pCurrentWorld;
    sithInteractionResetTest_pSavedLocalPlayer  = sithPlayer_g_pLocalPlayerThing;
    sith_g_pHS = &sithInteractionResetTest_hostServices;
    sithInteractionResetTest_numAsserts = 0;

    sithCollision_ResetGlobals();
    sithCollision_Startup();
    sithCog_ResetGlobals();
    sithControl_ClearKeyOverrides();
    sithPlayerControls_Reset();
    sithWeapon_ResetGlobals();
    sithWeapon_SetQuickWhipEnabled(J3D_QOL_VALUE(1, 0));
    sithInteractionResetTest_ResetScene();
}

TEST_TEAR_DOWN(sithInteractionReset)
{
    sithCollision_Shutdown();
    sithWorld_g_pCurrentWorld      = sithInteractionResetTest_pSavedWorld;
    sithPlayer_g_pLocalPlayerThing = sithInteractionResetTest_pSavedLocalPlayer;
    sith_g_pHS                     = sithInteractionResetTest_pSavedHostServices;

    sithTime_g_bFixedStep         = sithInteractionResetTest_bSavedFixedStep;
    sithTime_g_frameTime          = sithInteractionResetTest_savedFrameTime;
    sithTime_g_frameTimeFlex      = sithInteractionResetTest_savedFrameTimeFlex;
    sithTime_g_fps                = sithInteractionResetTest_savedFps;
    sithTime_g_msecGameTime       = sithInteractionResetTest_savedMsecGameTime;
    sithTime_g_secGameTime        = sithInteractionResetTest_savedSecGameTime;
    sithTime_g_secRenderGameTime  = sithInteractionResetTest_savedSecRenderGameTime;
    sithTime_g_clockTime          = sithInteractionResetTest_savedClockTime;
    sithPlayerActions_msecCurActivateTime = sithInteractionResetTest_savedActivateTime;

    TEST_ASSERT_EQUAL_INT(0, sithInteractionResetTest_numAsserts);
}

// Added: the test harness's platform clock reads 0, while sithTime_SetFrameTime asserts a
// nonzero previous clock time; a real frame has the wall clock there before fixed step takes over.
static void sithInteractionResetTest_TickFixed(uint32_t frameTime)
{
    if ( sithTime_g_clockTime == 0u )
    {
        sithTime_g_clockTime = 1u;
    }
    sithTime_SetFrameTime(frameTime);
}

static void sithInteractionResetTest_SetFixedGameTime(uint32_t msecTime)
{
    sithTime_SetFixedStep(1);
    sithTime_SetGameTime(msecTime);
    sithInteractionResetTest_TickFixed(10u);
}

static void sithInteractionResetTest_AssertTargetFoundAndPressed(void)
{
    SithPlayerActionsTarget target;
    TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERACTIONS_TARGET_SURFACE, target.kind);
    TEST_ASSERT_EQUAL_PTR(&sithInteractionResetTest_surface, target.pSurface);
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));
}

TEST(sithInteractionReset, UseWorksAfterSaveLoadWithFixedStep)
{
    sithInteractionResetTest_SetFixedGameTime(10000u);
    TEST_ASSERT_EQUAL_UINT32(10010u, sithTime_g_clockTime);
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_UINT32(10010u, sithPlayerActions_msecCurActivateTime);

    sithPlayerControls_Reset();

    sithTime_SetGameTime(2000u);
    sithInteractionResetTest_TickFixed(10u);
    TEST_ASSERT_EQUAL_UINT32(2010u, sithTime_g_clockTime);

    sithInteractionResetTest_AssertTargetFoundAndPressed();
}

TEST(sithInteractionReset, UseWorksAfterLevelChangeWithFixedStep)
{
    sithInteractionResetTest_SetFixedGameTime(10000u);
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));

    sithPlayerControls_Reset();
    sithTime_Reset();
    TEST_ASSERT_EQUAL_UINT32(0u, sithTime_g_msecGameTime);
    for ( int i = 0; i < 50; ++i )
    {
        sithInteractionResetTest_TickFixed(10u);
    }
    TEST_ASSERT_EQUAL_UINT32(500u, sithTime_g_clockTime);

    sithInteractionResetTest_AssertTargetFoundAndPressed();
}

TEST(sithInteractionReset, RepeatGuardStillRefusesWithin500ms)
{
    sithInteractionResetTest_SetFixedGameTime(1000u);
    TEST_ASSERT_EQUAL_UINT32(1010u, sithTime_g_clockTime);
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));

    sithTime_SetGameTime(1090u);
    sithInteractionResetTest_TickFixed(10u);
    TEST_ASSERT_EQUAL_UINT32(1100u, sithTime_g_clockTime);
    SithPlayerActionsTarget target;
    TEST_ASSERT_FALSE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_Activate(PLAYER));

    sithTime_SetGameTime(1590u);
    sithInteractionResetTest_TickFixed(10u);
    TEST_ASSERT_EQUAL_UINT32(1600u, sithTime_g_clockTime);
    TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));

    sithTime_SetFixedStep(0);
    sithPlayerActions_msecCurActivateTime = 0;
    sithTime_g_clockTime = 1000u;
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));

    sithTime_g_clockTime = 1100u;
    TEST_ASSERT_FALSE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_Activate(PLAYER));

    sithTime_g_clockTime = 1600u;
    TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
}

TEST(sithInteractionReset, ResetGlobalsClearsTheActivateTime)
{
    sithTime_g_clockTime = 1000u;
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_UINT32(1000u, sithPlayerActions_msecCurActivateTime);

    sithPlayerActions_ResetGlobals();
    TEST_ASSERT_EQUAL_UINT32(0u, sithPlayerActions_msecCurActivateTime);
}

TEST_GROUP_RUNNER(sithInteractionReset)
{
    RUN_TEST_CASE(sithInteractionReset, UseWorksAfterSaveLoadWithFixedStep);
    RUN_TEST_CASE(sithInteractionReset, UseWorksAfterLevelChangeWithFixedStep);
    RUN_TEST_CASE(sithInteractionReset, RepeatGuardStillRefusesWithin500ms);
    RUN_TEST_CASE(sithInteractionReset, ResetGlobalsClearsTheActivateTime);
}
