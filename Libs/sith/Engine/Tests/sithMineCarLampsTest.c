// Added: tests of the minecar lamps that react to speed. The pure evaluation is checked at rest, in
// between and at top speed, for monotonic growth, flicker limits, smoothness, determinism and input
// that is not finite; the two Apply functions are checked to recognise only a minecar and its own
// rear light and to change only the drawn light copy.
#include <unity_fixture.h>

#include <rdroid/Main/rdroid.h>
#include <sith/Engine/sithMineCarLamps.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithThing.h>

#include <float.h>
#include <math.h>
#include <string.h>

#define SITHMINECARLAMPSTEST_FULLSPEED    1.25f // the car's top speed; full level is reached below it
#define SITHMINECARLAMPSTEST_FLICKERSPEED (0.82f / 1.12f)

static SithThing sithMineCarLampsTest_car;
static SithThing sithMineCarLampsTest_rearLight;
static SithMineCarUserBlock sithMineCarLampsTest_block;

static bool sithMineCarLampsTest_bSavedEnabled;
static bool sithMineCarLampsTest_bSavedPerPixelLighting;
static bool sithMineCarLampsTest_bSavedFixedStep;
static float sithMineCarLampsTest_savedRenderTime;

static void sithMineCarLampsTest_AssertNoChange(const SithMineCarLampFactors* pFactors)
{
    TEST_ASSERT_TRUE(pFactors->headBrightness == 1.0f);
    TEST_ASSERT_TRUE(pFactors->headRadius == 1.0f);
    TEST_ASSERT_TRUE(pFactors->rearBrightness == 1.0f);
    TEST_ASSERT_TRUE(pFactors->rearRadius == 1.0f);
    TEST_ASSERT_TRUE(pFactors->rearHeat == 0.0f);
}

static rdLight sithMineCarLampsTest_MakeLight(float red, float green, float blue, float radius)
{
    rdLight light;
    memset(&light, 0, sizeof(light));
    light.num         = 7;
    light.type        = 3;
    light.bEnabled    = 1;
    light.direction.x = 0.1f;
    light.direction.y = 0.2f;
    light.direction.z = 0.3f;
    light.color.red   = red;
    light.color.green = green;
    light.color.blue  = blue;
    light.color.alpha = 0.08f;
    light.minRadius   = radius;
    light.maxRadius   = radius * 1.5f;
    return light;
}

static void sithMineCarLampsTest_AssertOtherFieldsSame(const rdLight* pExpected, const rdLight* pActual)
{
    TEST_ASSERT_EQUAL_INT(pExpected->num, pActual->num);
    TEST_ASSERT_EQUAL_INT(pExpected->type, pActual->type);
    TEST_ASSERT_EQUAL_INT(pExpected->bEnabled, pActual->bEnabled);
    TEST_ASSERT_EQUAL_MEMORY(&pExpected->direction, &pActual->direction, sizeof(pExpected->direction));
    TEST_ASSERT_TRUE(pExpected->color.alpha == pActual->color.alpha);
}

// Applies both functions with pThing and requires that neither changes the light.
static void sithMineCarLampsTest_AssertUntouched(const SithThing* pThing)
{
    const rdLight before = sithMineCarLampsTest_MakeLight(1.0f, 0.5f, 0.25f, 0.08f);
    rdLight light        = before;
    sithMineCarLamps_ApplyHeadLight(pThing, &light);
    sithMineCarLamps_ApplyRearLight(pThing, &light);
    TEST_ASSERT_EQUAL_MEMORY(&before, &light, sizeof(light));
}

TEST_GROUP(sithMineCarLamps);

TEST_SETUP(sithMineCarLamps)
{
    sithMineCarLampsTest_bSavedEnabled          = sithMineCarLamps_IsEnabled();
    sithMineCarLampsTest_bSavedPerPixelLighting = rdGetPerPixelLighting();
    sithMineCarLampsTest_bSavedFixedStep        = sithTime_g_bFixedStep != 0;
    sithMineCarLampsTest_savedRenderTime        = sithTime_g_secRenderGameTime;

    sithTime_g_bFixedStep        = 1;
    sithTime_g_secRenderGameTime = 1.25f;
    rdSetPerPixelLighting(true);
    sithMineCarLamps_SetEnabled(true);

    memset(&sithMineCarLampsTest_car, 0, sizeof(sithMineCarLampsTest_car));
    memset(&sithMineCarLampsTest_rearLight, 0, sizeof(sithMineCarLampsTest_rearLight));
    memset(&sithMineCarLampsTest_block, 0, sizeof(sithMineCarLampsTest_block));

    sithMineCarLampsTest_block.type                                   = SITHMINECAR_PLAYER;
    sithMineCarLampsTest_block.state.lights.numRearLights             = 1;
    sithMineCarLampsTest_block.state.lights.aRearLights[0].pLightThing = &sithMineCarLampsTest_rearLight;

    // A velocity of length 1.25, at full level.
    sithMineCarLampsTest_car.type                          = SITH_THING_PLAYER;
    sithMineCarLampsTest_car.signature                     = 0x12345678u;
    sithMineCarLampsTest_car.moveType                      = SITH_MT_PHYSICS;
    sithMineCarLampsTest_car.moveInfo.physics.flags        = SITH_PF_MINECAR;
    sithMineCarLampsTest_car.moveInfo.physics.velocity.x   = 0.75f;
    sithMineCarLampsTest_car.moveInfo.physics.velocity.y   = -1.0f;
    sithMineCarLampsTest_car.userblock.pMinecar            = &sithMineCarLampsTest_block;

    sithMineCarLampsTest_rearLight.type                                       = SITH_THING_GHOST;
    sithMineCarLampsTest_rearLight.signature                                  = 99u;
    sithMineCarLampsTest_rearLight.attach.flags                               = SITH_ATTACH_THING | SITH_ATTACH_NOMOVE;
    sithMineCarLampsTest_rearLight.attach.attachedToStructure.pThingAttached = &sithMineCarLampsTest_car;
}

TEST_TEAR_DOWN(sithMineCarLamps)
{
    sithMineCarLamps_SetEnabled(sithMineCarLampsTest_bSavedEnabled);
    rdSetPerPixelLighting(sithMineCarLampsTest_bSavedPerPixelLighting);
    sithTime_g_bFixedStep        = sithMineCarLampsTest_bSavedFixedStep ? 1 : 0;
    sithTime_g_secRenderGameTime = sithMineCarLampsTest_savedRenderTime;
}

TEST(sithMineCarLamps, EvaluateAtRestAndHalfLevel)
{
    SithMineCarLampFactors factors;
    memset(&factors, 0xFF, sizeof(factors));
    sithMineCarLamps_Evaluate(1u, 0.0f, 3.0f, &factors);
    TEST_ASSERT_EQUAL_FLOAT(0.75f, factors.headBrightness);
    TEST_ASSERT_EQUAL_FLOAT(0.85f, factors.headRadius);
    TEST_ASSERT_EQUAL_FLOAT(0.7f, factors.rearBrightness);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, factors.rearRadius);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, factors.rearHeat);

    memset(&factors, 0xFF, sizeof(factors));
    sithMineCarLamps_Evaluate(1u, 0.5f / 1.12f, 3.0f, &factors);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, factors.headBrightness);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.05f, factors.headRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.85f, factors.rearBrightness);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.5f, factors.rearRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.075f, factors.rearHeat);

    // The direction of travel does not matter.
    SithMineCarLampFactors backward;
    sithMineCarLamps_Evaluate(1u, -0.5f / 1.12f, 3.0f, &backward);
    TEST_ASSERT_EQUAL_MEMORY(&factors, &backward, sizeof(factors));
}

TEST(sithMineCarLamps, EvaluateAtTopSpeedIsFullLevelAndClamped)
{
    const float aSpeeds[] = { 1.0f / 1.12f + 1e-4f, SITHMINECARLAMPSTEST_FULLSPEED, 1000.0f, FLT_MAX };
    SithMineCarLampFactors first;
    sithMineCarLamps_Evaluate(1u, aSpeeds[0], 3.0f, &first);
    TEST_ASSERT_FLOAT_WITHIN(1.25f * 0.05f + 1e-5f, 1.25f, first.headBrightness);
    TEST_ASSERT_EQUAL_FLOAT(1.25f, first.headRadius);
    TEST_ASSERT_FLOAT_WITHIN(0.15f + 1e-5f, 1.0f, first.rearBrightness);
    TEST_ASSERT_EQUAL_FLOAT(2.0f, first.rearRadius);
    TEST_ASSERT_EQUAL_FLOAT(0.15f, first.rearHeat);

    for ( size_t i = 1; i < sizeof(aSpeeds) / sizeof(aSpeeds[0]); ++i )
    {
        SithMineCarLampFactors factors;
        sithMineCarLamps_Evaluate(1u, aSpeeds[i], 3.0f, &factors);
        TEST_ASSERT_EQUAL_MEMORY(&first, &factors, sizeof(first));
    }
}

TEST(sithMineCarLamps, EvaluateGrowsWithSpeedWithoutJumps)
{
    SithMineCarLampFactors prev;
    sithMineCarLamps_Evaluate(5u, 0.0f, 3.0f, &prev);
    for ( int i = 1; i <= 1250; ++i )
    {
        const float speed = (float)i * 0.001f;
        SithMineCarLampFactors cur;
        sithMineCarLamps_Evaluate(5u, speed, 3.0f, &cur);

        // No step is larger than a thousandth of speed can explain, also where the flicker starts.
        TEST_ASSERT_FLOAT_WITHIN(0.002f, prev.headBrightness, cur.headBrightness);
        TEST_ASSERT_FLOAT_WITHIN(0.002f, prev.headRadius, cur.headRadius);
        TEST_ASSERT_FLOAT_WITHIN(0.002f, prev.rearBrightness, cur.rearBrightness);
        TEST_ASSERT_FLOAT_WITHIN(0.002f, prev.rearRadius, cur.rearRadius);
        TEST_ASSERT_FLOAT_WITHIN(0.002f, prev.rearHeat, cur.rearHeat);

        TEST_ASSERT_TRUE(cur.headRadius >= prev.headRadius);
        TEST_ASSERT_TRUE(cur.rearRadius >= prev.rearRadius);
        TEST_ASSERT_TRUE(cur.rearHeat >= prev.rearHeat);
        if ( speed < SITHMINECARLAMPSTEST_FLICKERSPEED )
        {
            TEST_ASSERT_TRUE(cur.headBrightness > prev.headBrightness);
            TEST_ASSERT_TRUE(cur.rearBrightness > prev.rearBrightness);
        }
        prev = cur;
    }
}

TEST(sithMineCarLamps, NoFlickerBelowTheFlickerLevel)
{
    SithMineCarLampFactors first;
    sithMineCarLamps_Evaluate(1u, SITHMINECARLAMPSTEST_FLICKERSPEED - 0.001f, 0.0f, &first);
    for ( int i = 1; i <= 600; ++i )
    {
        SithMineCarLampFactors factors;
        sithMineCarLamps_Evaluate((uint32_t)i, SITHMINECARLAMPSTEST_FLICKERSPEED - 0.001f, (float)i / 60.0f, &factors);
        TEST_ASSERT_EQUAL_MEMORY(&first, &factors, sizeof(first));
    }
}

TEST(sithMineCarLamps, FlickerStaysInItsLimitsAndIsSmooth)
{
    for ( uint32_t seed = 1u; seed <= 8u; ++seed )
    {
        float minHead = 10.0f, maxHead = 0.0f, minRear = 10.0f, maxRear = 0.0f;
        SithMineCarLampFactors prev;
        sithMineCarLamps_Evaluate(seed, SITHMINECARLAMPSTEST_FULLSPEED, 0.0f, &prev);
        for ( int i = 1; i <= 144 * 60; ++i )
        {
            SithMineCarLampFactors cur;
            sithMineCarLamps_Evaluate(seed, SITHMINECARLAMPSTEST_FULLSPEED, (float)i / 144.0f, &cur);
            TEST_ASSERT_FLOAT_WITHIN(1.25f * 0.05f + 1e-5f, 1.25f, cur.headBrightness);
            TEST_ASSERT_FLOAT_WITHIN(0.15f + 1e-5f, 1.0f, cur.rearBrightness);
            TEST_ASSERT_FLOAT_WITHIN(0.02f, prev.headBrightness, cur.headBrightness);
            TEST_ASSERT_FLOAT_WITHIN(0.05f, prev.rearBrightness, cur.rearBrightness);
            // Only the brightness flickers.
            TEST_ASSERT_TRUE(cur.headRadius == prev.headRadius);
            TEST_ASSERT_TRUE(cur.rearRadius == prev.rearRadius);
            TEST_ASSERT_TRUE(cur.rearHeat == prev.rearHeat);

            minHead = fminf(minHead, cur.headBrightness);
            maxHead = fmaxf(maxHead, cur.headBrightness);
            minRear = fminf(minRear, cur.rearBrightness);
            maxRear = fmaxf(maxRear, cur.rearBrightness);
            prev    = cur;
        }

        // It uses at least half of the allowed range in a minute.
        TEST_ASSERT_TRUE(maxHead - minHead > 1.25f * 0.05f);
        TEST_ASSERT_TRUE(maxRear - minRear > 0.15f);
    }
}

TEST(sithMineCarLamps, FlickerIsTheSameForTheSameSeedAndTimeOnly)
{
    int numDifferentSeeds = 0;
    for ( int i = 0; i < 100; ++i )
    {
        const float t = (float)i * 0.037f;
        SithMineCarLampFactors a;
        SithMineCarLampFactors b;
        SithMineCarLampFactors c;
        sithMineCarLamps_Evaluate(1u, SITHMINECARLAMPSTEST_FULLSPEED, t, &a);
        sithMineCarLamps_Evaluate(1u, SITHMINECARLAMPSTEST_FULLSPEED, t, &b);
        sithMineCarLamps_Evaluate(2u, SITHMINECARLAMPSTEST_FULLSPEED, t, &c);
        TEST_ASSERT_EQUAL_MEMORY(&a, &b, sizeof(a));
        numDifferentSeeds += memcmp(&a, &c, sizeof(a)) != 0 ? 1 : 0;
    }
    TEST_ASSERT_TRUE(numDifferentSeeds > 90);
}

TEST(sithMineCarLamps, InputThatIsNotFiniteChangesNothing)
{
    const float aBad[] = { NAN, INFINITY, -INFINITY };
    for ( size_t i = 0; i < sizeof(aBad) / sizeof(aBad[0]); ++i )
    {
        SithMineCarLampFactors factors;
        memset(&factors, 0xFF, sizeof(factors));
        sithMineCarLamps_Evaluate(1u, aBad[i], 1.0f, &factors);
        sithMineCarLampsTest_AssertNoChange(&factors);

        memset(&factors, 0xFF, sizeof(factors));
        sithMineCarLamps_Evaluate(1u, SITHMINECARLAMPSTEST_FULLSPEED, aBad[i], &factors);
        sithMineCarLampsTest_AssertNoChange(&factors);

        sithMineCarLampsTest_car.moveInfo.physics.velocity.y = aBad[i];
        sithMineCarLampsTest_AssertUntouched(&sithMineCarLampsTest_car);
        sithMineCarLampsTest_AssertUntouched(&sithMineCarLampsTest_rearLight);
    }

    sithMineCarLamps_Evaluate(1u, 1.0f, 1.0f, NULL); // must not crash
}

TEST(sithMineCarLamps, IsMineCarNeedsThePhysicsTheBlockAndItsType)
{
    SithThing* pCar = &sithMineCarLampsTest_car;
    TEST_ASSERT_FALSE(sithMineCarLamps_IsMineCar(NULL));
    TEST_ASSERT_TRUE(sithMineCarLamps_IsMineCar(pCar));

    // An enemy's car counts too; everything else that shares the block does not.
    pCar->type                      = SITH_THING_ACTOR;
    sithMineCarLampsTest_block.type = SITHMINECAR_MINECAR_AI;
    TEST_ASSERT_TRUE(sithMineCarLamps_IsMineCar(pCar));

    const int aOtherTypes[] = { SITHMINECAR_DEFAULT, SITHMINECAR_KILLTRUCK_AI, SITHMINECAR_JEEP_AI,
        SITHMINECAR_BOULDER, SITHMINECAR_TRUCK_AI };
    for ( size_t i = 0; i < sizeof(aOtherTypes) / sizeof(aOtherTypes[0]); ++i )
    {
        sithMineCarLampsTest_block.type = aOtherTypes[i];
        TEST_ASSERT_FALSE(sithMineCarLamps_IsMineCar(pCar));
        sithMineCarLampsTest_AssertUntouched(pCar);
        sithMineCarLampsTest_AssertUntouched(&sithMineCarLampsTest_rearLight);
    }
    sithMineCarLampsTest_block.type = SITHMINECAR_PLAYER;

    // No user block yet.
    pCar->userblock.pMinecar = NULL;
    TEST_ASSERT_FALSE(sithMineCarLamps_IsMineCar(pCar));
    TEST_ASSERT_NULL(sithMineCarLamps_GetRearLightCar(&sithMineCarLampsTest_rearLight));
    pCar->userblock.pMinecar = &sithMineCarLampsTest_block;

    // Another actor whose block is not a minecar's, another move type, a freed thing.
    pCar->moveInfo.physics.flags = SITH_PF_JEEP;
    TEST_ASSERT_FALSE(sithMineCarLamps_IsMineCar(pCar));
    pCar->moveInfo.physics.flags = SITH_PF_MINECAR;
    pCar->moveType               = SITH_MT_PATH;
    TEST_ASSERT_FALSE(sithMineCarLamps_IsMineCar(pCar));
    pCar->moveType = SITH_MT_PHYSICS;
    pCar->type     = SITH_THING_FREE;
    TEST_ASSERT_FALSE(sithMineCarLamps_IsMineCar(pCar));
}

TEST(sithMineCarLamps, RearLightBelongsToTheCarThatListsIt)
{
    SithThing* pLight = &sithMineCarLampsTest_rearLight;
    TEST_ASSERT_NULL(sithMineCarLamps_GetRearLightCar(NULL));
    TEST_ASSERT_EQUAL_PTR(&sithMineCarLampsTest_car, sithMineCarLamps_GetRearLightCar(pLight));
    TEST_ASSERT_NULL(sithMineCarLamps_GetRearLightCar(&sithMineCarLampsTest_car));

    // An unrelated light on the same car.
    SithThing other = *pLight;
    TEST_ASSERT_NULL(sithMineCarLamps_GetRearLightCar(&other));
    sithMineCarLampsTest_AssertUntouched(&other);

    // Not attached any more, attached to a surface, or to nothing.
    pLight->attach.flags = 0;
    TEST_ASSERT_NULL(sithMineCarLamps_GetRearLightCar(pLight));
    pLight->attach.flags = SITH_ATTACH_SURFACE;
    TEST_ASSERT_NULL(sithMineCarLamps_GetRearLightCar(pLight));
    pLight->attach.flags                              = SITH_ATTACH_THING;
    pLight->attach.attachedToStructure.pThingAttached = NULL;
    TEST_ASSERT_NULL(sithMineCarLamps_GetRearLightCar(pLight));
    pLight->attach.attachedToStructure.pThingAttached = &sithMineCarLampsTest_car;

    // Entries behind the count are not lights, and a count that is too large stays in the array.
    sithMineCarLampsTest_block.state.lights.numRearLights = 0;
    TEST_ASSERT_NULL(sithMineCarLamps_GetRearLightCar(pLight));
    sithMineCarLampsTest_block.state.lights.numRearLights              = 1000;
    sithMineCarLampsTest_block.state.lights.aRearLights[0].pLightThing = NULL;
    TEST_ASSERT_NULL(sithMineCarLamps_GetRearLightCar(pLight));
}

TEST(sithMineCarLamps, ApplyHeadLightChangesOnlyTheLightCopy)
{
    const SithThing savedCar   = sithMineCarLampsTest_car;
    const rdLight before       = sithMineCarLampsTest_MakeLight(0.8f, 0.6f, 0.4f, 2.0f);
    rdLight light              = before;
    SithMineCarLampFactors expected;
    sithMineCarLamps_Evaluate(sithMineCarLampsTest_car.signature, 1.25f, sithTime_g_secRenderGameTime, &expected);

    sithMineCarLamps_ApplyHeadLight(&sithMineCarLampsTest_car, &light);
    TEST_ASSERT_EQUAL_FLOAT(0.8f * expected.headBrightness, light.color.red);
    TEST_ASSERT_EQUAL_FLOAT(0.6f * expected.headBrightness, light.color.green);
    TEST_ASSERT_EQUAL_FLOAT(0.4f * expected.headBrightness, light.color.blue);
    TEST_ASSERT_EQUAL_FLOAT(2.5f, light.minRadius);
    TEST_ASSERT_EQUAL_FLOAT(3.75f, light.maxRadius);
    sithMineCarLampsTest_AssertOtherFieldsSame(&before, &light);
    TEST_ASSERT_EQUAL_MEMORY(&savedCar, &sithMineCarLampsTest_car, sizeof(savedCar));

    // The rear light thing is no car.
    light = before;
    sithMineCarLamps_ApplyHeadLight(&sithMineCarLampsTest_rearLight, &light);
    TEST_ASSERT_EQUAL_MEMORY(&before, &light, sizeof(light));

    sithMineCarLamps_ApplyHeadLight(&sithMineCarLampsTest_car, NULL); // must not crash
}

TEST(sithMineCarLamps, ApplyRearLightChangesOnlyTheLightCopy)
{
    const SithThing savedCar             = sithMineCarLampsTest_car;
    const SithThing savedLightThing      = sithMineCarLampsTest_rearLight;
    const SithMineCarUserBlock savedBlock = sithMineCarLampsTest_block;
    const rdLight before                 = sithMineCarLampsTest_MakeLight(1.0f, 0.0f, 0.0f, 0.08f);
    rdLight light                        = before;

    // The seed is the car's signature, not the light thing's.
    SithMineCarLampFactors expected;
    sithMineCarLamps_Evaluate(sithMineCarLampsTest_car.signature, 1.25f, sithTime_g_secRenderGameTime, &expected);

    sithMineCarLamps_ApplyRearLight(&sithMineCarLampsTest_rearLight, &light);
    TEST_ASSERT_EQUAL_FLOAT(expected.rearBrightness, light.color.red);
    TEST_ASSERT_EQUAL_FLOAT(expected.rearBrightness * 0.15f, light.color.green);
    TEST_ASSERT_EQUAL_FLOAT(expected.rearBrightness * 0.15f, light.color.blue);
    TEST_ASSERT_EQUAL_FLOAT(0.16f, light.minRadius);
    TEST_ASSERT_EQUAL_FLOAT(0.24f, light.maxRadius);
    sithMineCarLampsTest_AssertOtherFieldsSame(&before, &light);
    TEST_ASSERT_EQUAL_MEMORY(&savedCar, &sithMineCarLampsTest_car, sizeof(savedCar));
    TEST_ASSERT_EQUAL_MEMORY(&savedLightThing, &sithMineCarLampsTest_rearLight, sizeof(savedLightThing));
    TEST_ASSERT_EQUAL_MEMORY(&savedBlock, &sithMineCarLampsTest_block, sizeof(savedBlock));

    // The car's own thing light is not a rear light.
    light = before;
    sithMineCarLamps_ApplyRearLight(&sithMineCarLampsTest_car, &light);
    TEST_ASSERT_EQUAL_MEMORY(&before, &light, sizeof(light));

    sithMineCarLamps_ApplyRearLight(&sithMineCarLampsTest_rearLight, NULL); // must not crash
}

TEST(sithMineCarLamps, RearRadiusStaysWithoutPerPixelLighting)
{
    const rdLight before = sithMineCarLampsTest_MakeLight(1.0f, 0.0f, 0.0f, 0.08f);
    rdLight light        = before;
    rdSetPerPixelLighting(false);
    sithMineCarLamps_ApplyRearLight(&sithMineCarLampsTest_rearLight, &light);
    TEST_ASSERT_TRUE(before.minRadius == light.minRadius);
    TEST_ASSERT_TRUE(before.maxRadius == light.maxRadius);
    TEST_ASSERT_TRUE(light.color.green > 0.0f);

    // The head light grows either way.
    light = before;
    sithMineCarLamps_ApplyHeadLight(&sithMineCarLampsTest_car, &light);
    TEST_ASSERT_EQUAL_FLOAT(before.minRadius * 1.25f, light.minRadius);
}

TEST(sithMineCarLamps, OffAndOtherThingsChangeNothing)
{
    sithMineCarLampsTest_AssertUntouched(NULL);

    SithThing actor;
    memset(&actor, 0, sizeof(actor));
    actor.type     = SITH_THING_ACTOR;
    actor.moveType = SITH_MT_PHYSICS;
    actor.moveInfo.physics.velocity.x = 1.0f;
    sithMineCarLampsTest_AssertUntouched(&actor);

    sithMineCarLamps_SetEnabled(false);
    TEST_ASSERT_FALSE(sithMineCarLamps_IsEnabled());
    sithMineCarLampsTest_AssertUntouched(&sithMineCarLampsTest_car);
    sithMineCarLampsTest_AssertUntouched(&sithMineCarLampsTest_rearLight);
}

TEST_GROUP_RUNNER(sithMineCarLamps)
{
    RUN_TEST_CASE(sithMineCarLamps, EvaluateAtRestAndHalfLevel);
    RUN_TEST_CASE(sithMineCarLamps, EvaluateAtTopSpeedIsFullLevelAndClamped);
    RUN_TEST_CASE(sithMineCarLamps, EvaluateGrowsWithSpeedWithoutJumps);
    RUN_TEST_CASE(sithMineCarLamps, NoFlickerBelowTheFlickerLevel);
    RUN_TEST_CASE(sithMineCarLamps, FlickerStaysInItsLimitsAndIsSmooth);
    RUN_TEST_CASE(sithMineCarLamps, FlickerIsTheSameForTheSameSeedAndTimeOnly);
    RUN_TEST_CASE(sithMineCarLamps, InputThatIsNotFiniteChangesNothing);
    RUN_TEST_CASE(sithMineCarLamps, IsMineCarNeedsThePhysicsTheBlockAndItsType);
    RUN_TEST_CASE(sithMineCarLamps, RearLightBelongsToTheCarThatListsIt);
    RUN_TEST_CASE(sithMineCarLamps, ApplyHeadLightChangesOnlyTheLightCopy);
    RUN_TEST_CASE(sithMineCarLamps, ApplyRearLightChangesOnlyTheLightCopy);
    RUN_TEST_CASE(sithMineCarLamps, RearRadiusStaysWithoutPerPixelLighting);
    RUN_TEST_CASE(sithMineCarLamps, OffAndOtherThingsChangeNothing);
}
