// Added: tests of the lighter's flame pose and glow pulse. Evaluate is checked against the
// formulae, ranges, variation and dips; BeginDraw/EndDraw are checked through the test seam that
// records the final flame pose and sprite draw scale.
#include <unity_fixture.h>

#include <rdroid/Primitives/rdModel3Flame.h>
#include <sith/Engine/sithFirelight.h>
#include <sith/Engine/sithFirelightFlame.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWorld.h>
#include <std/General/stdUtil.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SITHFIRELIGHTFLAMETEST_STEPS_PER_SECOND 144

static bool sithFirelightFlameTest_bHasPose;
static rdModel3FlamePose sithFirelightFlameTest_pose;
static float sithFirelightFlameTest_drawScale = 1.0f;
static int sithFirelightFlameTest_numPoseCalls;
static int sithFirelightFlameTest_numScaleCalls;

static SithWorld* sithFirelightFlameTest_pSavedWorld;
static bool sithFirelightFlameTest_bSavedFixedStep;
static float sithFirelightFlameTest_savedRenderTime;

static SithWorld sithFirelightFlameTest_world;
static SithThing sithFirelightFlameTest_aThings[8];

void sithFirelightFlameTest_SetPose(const rdModel3FlamePose* pPose)
{
    ++sithFirelightFlameTest_numPoseCalls;
    if ( !pPose )
    {
        sithFirelightFlameTest_bHasPose = false;
        memset(&sithFirelightFlameTest_pose, 0, sizeof(sithFirelightFlameTest_pose));
        return;
    }

    sithFirelightFlameTest_bHasPose = true;
    sithFirelightFlameTest_pose    = *pPose;
}

void J3DAPI sithFirelightFlameTest_SetDrawScale(float scale)
{
    ++sithFirelightFlameTest_numScaleCalls;
    sithFirelightFlameTest_drawScale = scale;
}

static void sithFirelightFlameTest_ResetRecorder(void)
{
    sithFirelightFlameTest_bHasPose      = false;
    sithFirelightFlameTest_drawScale     = 1.0f;
    sithFirelightFlameTest_numPoseCalls  = 0;
    sithFirelightFlameTest_numScaleCalls = 0;
    memset(&sithFirelightFlameTest_pose, 0, sizeof(sithFirelightFlameTest_pose));
}

static void sithFirelightFlameTest_SetupThing(SithThing* pThing, SithThingType type,
    uint32_t signature, const char* pName)
{
    memset(pThing, 0, sizeof(*pThing));
    pThing->type      = type;
    pThing->signature = signature;
    snprintf(pThing->aName, sizeof(pThing->aName), "%s", pName);
}

static void sithFirelightFlameTest_ResetWorld(void)
{
    memset(&sithFirelightFlameTest_world, 0, sizeof(sithFirelightFlameTest_world));
    memset(sithFirelightFlameTest_aThings, 0, sizeof(sithFirelightFlameTest_aThings));
    sithFirelightFlameTest_world.aThings   = sithFirelightFlameTest_aThings;
    sithFirelightFlameTest_world.numThings = 0;
    sithWorld_g_pCurrentWorld              = &sithFirelightFlameTest_world;
}

static void sithFirelightFlameTest_AddWorldThing(const SithThing* pThing)
{
    TEST_ASSERT_TRUE(sithFirelightFlameTest_world.numThings
        < STD_ARRAYLEN(sithFirelightFlameTest_aThings));
    sithFirelightFlameTest_aThings[sithFirelightFlameTest_world.numThings++] = *pThing;
}

TEST_GROUP(sithFirelightFlame);

TEST_SETUP(sithFirelightFlame)
{
    sithFirelightFlameTest_pSavedWorld      = sithWorld_g_pCurrentWorld;
    sithFirelightFlameTest_bSavedFixedStep  = sithTime_g_bFixedStep != 0;
    sithFirelightFlameTest_savedRenderTime  = sithTime_g_secRenderGameTime;
    sithFirelight_SetEnabled(false);
    sithFirelightFlameTest_ResetRecorder();
    sithFirelightFlameTest_ResetWorld();
    sithTime_g_bFixedStep       = 1;
    sithTime_g_secRenderGameTime = 0.0f;
}

TEST_TEAR_DOWN(sithFirelightFlame)
{
    sithFirelight_SetEnabled(false);
    sithWorld_g_pCurrentWorld    = sithFirelightFlameTest_pSavedWorld;
    sithTime_g_bFixedStep        = sithFirelightFlameTest_bSavedFixedStep ? 1 : 0;
    sithTime_g_secRenderGameTime = sithFirelightFlameTest_savedRenderTime;
    sithFirelightFlameTest_ResetRecorder();
}

TEST(sithFirelightFlame, EvaluateIsDeterministicInRangeVariesAndShrinksOnDips)
{
    SithFirelightFlame first;
    SithFirelightFlame second;
    sithFirelightFlame_Evaluate(1u, 1.234f, &first);
    sithFirelightFlame_Evaluate(1u, 1.234f, &second);
    TEST_ASSERT_EQUAL_MEMORY(&first, &second, sizeof(first));

    const int numSteps = 60 * SITHFIRELIGHTFLAMETEST_STEPS_PER_SECOND;
    for ( uint32_t seed = 1u; seed <= 8u; ++seed )
    {
        float minHeight = 1000.0f;
        float maxHeight = -1000.0f;
        float minWidth  = 1000.0f;
        float maxWidth  = -1000.0f;
        float minLeanX  = 1000.0f;
        float maxLeanX  = -1000.0f;
        float minLeanZ  = 1000.0f;
        float maxLeanZ  = -1000.0f;
        float minGlow   = 1000.0f;
        float maxGlow   = -1000.0f;
        bool bSawDip    = false;

        for ( int i = 0; i <= numSteps; ++i )
        {
            const float t = (float)i / (float)SITHFIRELIGHTFLAMETEST_STEPS_PER_SECOND;
            SithFirelightFlicker light;
            sithFirelight_Evaluate(seed, t, &light);
            SithFirelightFlame flame;
            sithFirelightFlame_Evaluate(seed, t, &flame);

            const double dt = (double)t;
            const double b  = (double)light.brightness;
            double expectedHeight = 1.0 + 2.2 * (b - 1.0)
                + 0.24 * sithFirelight_ValueNoise(seed, 30u, dt, 9.0);
            if ( expectedHeight < 0.45 )
            {
                expectedHeight = 0.45;
            }
            else if ( expectedHeight > 1.3 )
            {
                expectedHeight = 1.3;
            }
            const double expectedWidth = 1.0 + 0.3 * (1.0 - expectedHeight);
            const double expectedLeanX = 0.0022
                * (0.7 * sithFirelight_ValueNoise(seed, 31u, dt, 2.3)
                    + 0.5 * sithFirelight_ValueNoise(seed, 33u, dt, 7.0));
            const double expectedLeanZ = 0.0022
                * (0.7 * sithFirelight_ValueNoise(seed, 32u, dt, 2.3)
                    + 0.5 * sithFirelight_ValueNoise(seed, 34u, dt, 7.0));
            const double expectedGlow = 1.0 + 1.2 * (b - 1.0);

            TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)expectedHeight, flame.height);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)expectedWidth, flame.width);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)expectedLeanX, flame.leanX);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)expectedLeanZ, flame.leanZ);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)expectedGlow, flame.glowScale);

            TEST_ASSERT_TRUE(flame.height >= 0.45f - 1e-6f && flame.height <= 1.300001f);
            TEST_ASSERT_TRUE(flame.width >= 0.909999f && flame.width <= 1.165001f);
            TEST_ASSERT_TRUE(fabsf(flame.leanX) <= 0.002641f);
            TEST_ASSERT_TRUE(fabsf(flame.leanZ) <= 0.002641f);
            TEST_ASSERT_TRUE(flame.glowScale >= 0.519999f && flame.glowScale <= 1.144001f);

            if ( flame.height < minHeight )
            {
                minHeight = flame.height;
            }
            if ( flame.height > maxHeight )
            {
                maxHeight = flame.height;
            }
            if ( flame.width < minWidth )
            {
                minWidth = flame.width;
            }
            if ( flame.width > maxWidth )
            {
                maxWidth = flame.width;
            }
            if ( flame.leanX < minLeanX )
            {
                minLeanX = flame.leanX;
            }
            if ( flame.leanX > maxLeanX )
            {
                maxLeanX = flame.leanX;
            }
            if ( flame.leanZ < minLeanZ )
            {
                minLeanZ = flame.leanZ;
            }
            if ( flame.leanZ > maxLeanZ )
            {
                maxLeanZ = flame.leanZ;
            }
            if ( flame.glowScale < minGlow )
            {
                minGlow = flame.glowScale;
            }
            if ( flame.glowScale > maxGlow )
            {
                maxGlow = flame.glowScale;
            }

            if ( light.brightness < 0.85f )
            {
                bSawDip = true;
                TEST_ASSERT_TRUE_MESSAGE(flame.height < 1.0f, "flame taller during a dip");
                TEST_ASSERT_TRUE_MESSAGE(flame.width > 1.0f, "flame not wider during a dip");
                TEST_ASSERT_TRUE_MESSAGE(flame.glowScale < 1.0f, "glow not dimmer during a dip");
            }
        }

        TEST_ASSERT_TRUE(bSawDip);
        TEST_ASSERT_TRUE(maxHeight - minHeight > 0.1f);
        TEST_ASSERT_TRUE(maxWidth - minWidth > 0.03f);
        TEST_ASSERT_TRUE(maxLeanX - minLeanX > 0.0005f);
        TEST_ASSERT_TRUE(maxLeanZ - minLeanZ > 0.0005f);
        TEST_ASSERT_TRUE(maxGlow - minGlow > 0.05f);
    }
}

TEST(sithFirelightFlame, BeginDrawDoesNothingWhenDisabledOrNull)
{
    SithThing glow;
    SithThing player;
    sithFirelightFlameTest_SetupThing(&glow, SITH_THING_SPRITE, 0x1234u, "zippo_glow");
    sithFirelightFlameTest_SetupThing(&player, SITH_THING_PLAYER, 0x5678u, "indiana");

    sithFirelight_SetEnabled(false);
    sithFirelightFlameTest_ResetRecorder();
    sithFirelightFlame_BeginDraw(&glow);
    sithFirelightFlame_BeginDraw(&player);
    sithFirelightFlame_BeginDraw(NULL);
    TEST_ASSERT_EQUAL_INT(0, sithFirelightFlameTest_numPoseCalls);
    TEST_ASSERT_EQUAL_INT(0, sithFirelightFlameTest_numScaleCalls);
    TEST_ASSERT_FALSE(sithFirelightFlameTest_bHasPose);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFirelightFlameTest_drawScale);
}

TEST(sithFirelightFlame, BeginDrawSetsGlowSpriteScaleAndLeavesOtherSpritesAlone)
{
    SithThing glow;
    SithThing other;
    sithFirelightFlameTest_SetupThing(&glow, SITH_THING_SPRITE, 0xA1B2C3D4u, "zippo_glow");
    sithFirelightFlameTest_SetupThing(&other, SITH_THING_SPRITE, 0x01020304u, "other_sprite");

    const float renderTime = 3.25f;
    sithTime_g_secRenderGameTime = renderTime;
    sithFirelight_SetEnabled(true);

    SithFirelightFlame expected;
    sithFirelightFlame_Evaluate(glow.signature, renderTime, &expected);
    sithFirelightFlameTest_ResetRecorder();
    sithFirelightFlame_BeginDraw(&glow);
    TEST_ASSERT_FALSE(sithFirelightFlameTest_bHasPose);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, expected.glowScale, sithFirelightFlameTest_drawScale);
    TEST_ASSERT_TRUE(sithFirelightFlameTest_numScaleCalls > 0);

    sithFirelightFlameTest_ResetRecorder();
    sithFirelightFlame_BeginDraw(&other);
    TEST_ASSERT_FALSE(sithFirelightFlameTest_bHasPose);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFirelightFlameTest_drawScale);
}

TEST(sithFirelightFlame, BeginDrawFindsThePlayersAttachedGlowAndUsesItsSignature)
{
    SithThing player;
    SithThing otherPlayer;
    SithThing glow;
    SithThing otherGlow;
    SithThing unrelated;
    sithFirelightFlameTest_SetupThing(&player, SITH_THING_PLAYER, 0x11111111u, "indiana");
    sithFirelightFlameTest_SetupThing(&otherPlayer, SITH_THING_PLAYER, 0x22222222u, "other");
    sithFirelightFlameTest_SetupThing(&unrelated, SITH_THING_SPRITE, 0x33333333u, "unrelated");
    sithFirelightFlameTest_SetupThing(&otherGlow, SITH_THING_SPRITE, 0x44444444u, "zippo_glow");
    otherGlow.thingInfo.spriteInfo.pThingMeshAttached = &otherPlayer;
    sithFirelightFlameTest_SetupThing(&glow, SITH_THING_SPRITE, 0xDEADBEEFu, "zippo_glow");
    glow.thingInfo.spriteInfo.pThingMeshAttached = &player;

    sithFirelightFlameTest_ResetWorld();
    sithFirelightFlameTest_AddWorldThing(&unrelated);
    sithFirelightFlameTest_AddWorldThing(&otherGlow);
    sithFirelightFlameTest_AddWorldThing(&glow);

    const float renderTime = 5.5f;
    sithTime_g_secRenderGameTime = renderTime;
    sithFirelight_SetEnabled(true);

    SithFirelightFlame expected;
    sithFirelightFlame_Evaluate(glow.signature, renderTime, &expected);

    sithFirelightFlameTest_ResetRecorder();
    sithFirelightFlame_BeginDraw(&player);
    TEST_ASSERT_TRUE(sithFirelightFlameTest_bHasPose);
    TEST_ASSERT_EQUAL_STRING("ziflame4_01.mat", sithFirelightFlameTest_pose.pMaterialName);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, expected.height, sithFirelightFlameTest_pose.height);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, expected.width, sithFirelightFlameTest_pose.width);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, expected.leanX, sithFirelightFlameTest_pose.leanX);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, expected.leanZ, sithFirelightFlameTest_pose.leanZ);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFirelightFlameTest_drawScale);
}

TEST(sithFirelightFlame, BeginDrawLeavesPlayersWithoutTheirOwnGlowPoseFree)
{
    SithThing player;
    SithThing otherPlayer;
    SithThing otherGlow;
    sithFirelightFlameTest_SetupThing(&player, SITH_THING_PLAYER, 0x11111111u, "indiana");
    sithFirelightFlameTest_SetupThing(&otherPlayer, SITH_THING_PLAYER, 0x22222222u, "other");
    sithFirelightFlameTest_SetupThing(&otherGlow, SITH_THING_SPRITE, 0x44444444u, "zippo_glow");
    otherGlow.thingInfo.spriteInfo.pThingMeshAttached = &otherPlayer;

    sithTime_g_secRenderGameTime = 1.25f;
    sithFirelight_SetEnabled(true);

    // NULL world is safe and leaves no pose.
    sithWorld_g_pCurrentWorld = NULL;
    sithFirelightFlameTest_ResetRecorder();
    sithFirelightFlame_BeginDraw(&player);
    TEST_ASSERT_FALSE(sithFirelightFlameTest_bHasPose);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFirelightFlameTest_drawScale);

    // No glow at all.
    sithFirelightFlameTest_ResetWorld();
    sithFirelightFlameTest_ResetRecorder();
    sithFirelightFlame_BeginDraw(&player);
    TEST_ASSERT_FALSE(sithFirelightFlameTest_bHasPose);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFirelightFlameTest_drawScale);

    // Glow attached to someone else.
    sithFirelightFlameTest_ResetWorld();
    sithFirelightFlameTest_AddWorldThing(&otherGlow);
    sithFirelightFlameTest_ResetRecorder();
    sithFirelightFlame_BeginDraw(&player);
    TEST_ASSERT_FALSE(sithFirelightFlameTest_bHasPose);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFirelightFlameTest_drawScale);
}

TEST(sithFirelightFlame, EndDrawResetsPoseAndScale)
{
    SithThing glow;
    SithThing player;
    sithFirelightFlameTest_SetupThing(&glow, SITH_THING_SPRITE, 0x1234u, "zippo_glow");
    sithFirelightFlameTest_SetupThing(&player, SITH_THING_PLAYER, 0x5678u, "indiana");
    sithFirelightFlameTest_SetupThing(&sithFirelightFlameTest_aThings[0], SITH_THING_SPRITE,
        glow.signature, "zippo_glow");
    sithFirelightFlameTest_aThings[0].thingInfo.spriteInfo.pThingMeshAttached = &player;
    sithFirelightFlameTest_world.numThings = 1;
    sithWorld_g_pCurrentWorld = &sithFirelightFlameTest_world;

    sithTime_g_secRenderGameTime = 2.0f;
    sithFirelight_SetEnabled(true);

    sithFirelightFlameTest_ResetRecorder();
    sithFirelightFlame_BeginDraw(&glow);
    TEST_ASSERT_TRUE(sithFirelightFlameTest_drawScale != 1.0f);
    sithFirelightFlame_EndDraw();
    TEST_ASSERT_FALSE(sithFirelightFlameTest_bHasPose);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFirelightFlameTest_drawScale);

    sithFirelightFlameTest_ResetRecorder();
    sithFirelightFlame_BeginDraw(&player);
    TEST_ASSERT_TRUE(sithFirelightFlameTest_bHasPose);
    sithFirelightFlame_EndDraw();
    TEST_ASSERT_FALSE(sithFirelightFlameTest_bHasPose);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithFirelightFlameTest_drawScale);
}

TEST_GROUP_RUNNER(sithFirelightFlame)
{
    RUN_TEST_CASE(sithFirelightFlame, EvaluateIsDeterministicInRangeVariesAndShrinksOnDips);
    RUN_TEST_CASE(sithFirelightFlame, BeginDrawDoesNothingWhenDisabledOrNull);
    RUN_TEST_CASE(sithFirelightFlame, BeginDrawSetsGlowSpriteScaleAndLeavesOtherSpritesAlone);
    RUN_TEST_CASE(sithFirelightFlame, BeginDrawFindsThePlayersAttachedGlowAndUsesItsSignature);
    RUN_TEST_CASE(sithFirelightFlame, BeginDrawLeavesPlayersWithoutTheirOwnGlowPoseFree);
    RUN_TEST_CASE(sithFirelightFlame, EndDrawResetsPoseAndScale);
}
