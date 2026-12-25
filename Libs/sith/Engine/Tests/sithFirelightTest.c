// Added: tests of the lighter's realistic firelight flicker. The pure evaluation is checked over
// long runs for range, smoothness, seed independence, aperiodicity, mean brightness and dips; Apply
// is checked to change only the drawn light and position copies and never the thing.
#include <unity_fixture.h>

#include <rdroid/Math/rdVector.h>
#include <rdroid/Primitives/rdModel3.h>
#include <sith/Engine/sithFirelight.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithThing.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SITHFIRELIGHTTEST_STEPS_PER_SECOND 144
#define SITHFIRELIGHTTEST_SECONDS          600

static float sithFirelightTest_OffsetLength(const rdVector3* pOffset)
{
    return sqrtf(pOffset->x * pOffset->x + pOffset->y * pOffset->y
        + pOffset->z * pOffset->z);
}

static void sithFirelightTest_SetupModelThing(SithThing* pThing, rdModel3* pModel,
    const char* pModelName, uint32_t signature)
{
    memset(pThing, 0, sizeof(*pThing));
    memset(pModel, 0, sizeof(*pModel));
    snprintf(pModel->aName, sizeof(pModel->aName), "%s", pModelName);
    pThing->signature = signature;
    pThing->renderData.type = RD_THING_MODEL3;
    pThing->renderData.data.pModel3 = pModel;
    snprintf(pThing->aName, sizeof(pThing->aName), "%s", "flame_thing");
}

static void sithFirelightTest_AssertSmooth(uint32_t seed, float startTime, int numSteps)
{
    SithFirelightFlicker prev;
    sithFirelight_Evaluate(seed, startTime, &prev);
    for ( int i = 1; i <= numSteps; ++i )
    {
        const float t = startTime + (float)i / (float)SITHFIRELIGHTTEST_STEPS_PER_SECOND;
        SithFirelightFlicker cur;
        sithFirelight_Evaluate(seed, t, &cur);

        const float dBrightness = fabsf(cur.brightness - prev.brightness);
        rdVector3 delta;
        rdVector_Sub3(&delta, &cur.offset, &prev.offset);
        const float offsetStep = sithFirelightTest_OffsetLength(&delta);

        TEST_ASSERT_TRUE_MESSAGE(dBrightness < 0.05f, "brightness step too large");
        TEST_ASSERT_TRUE_MESSAGE(offsetStep < 0.0005f, "offset step too large");

        prev = cur;
    }
}

TEST_GROUP(sithFirelight);

TEST_SETUP(sithFirelight)
{
    sithFirelight_SetEnabled(false);
}

TEST_TEAR_DOWN(sithFirelight)
{
    sithFirelight_SetEnabled(false);
}

TEST(sithFirelight, SameInputGivesSameBytesAndSeedsDiffer)
{
    SithFirelightFlicker first;
    SithFirelightFlicker second;
    sithFirelight_Evaluate(1u, 1.234f, &first);
    sithFirelight_Evaluate(1u, 1.234f, &second);
    TEST_ASSERT_EQUAL_MEMORY(&first, &second, sizeof(first));

    bool bAnyDifference = false;
    for ( int i = 0; i < 32; ++i )
    {
        const float t = 0.37f * (float)i;
        sithFirelight_Evaluate(1u, t, &first);
        sithFirelight_Evaluate(2u, t, &second);
        if ( memcmp(&first, &second, sizeof(first)) != 0 )
        {
            bAnyDifference = true;
        }
    }
    TEST_ASSERT_TRUE(bAnyDifference);
}

TEST(sithFirelight, ValuesStayInRangeOverTenMinutesForEightSeeds)
{
    const int numSteps = SITHFIRELIGHTTEST_SECONDS * SITHFIRELIGHTTEST_STEPS_PER_SECOND;
    for ( uint32_t seed = 1u; seed <= 8u; ++seed )
    {
        for ( int i = 0; i <= numSteps; ++i )
        {
            const float t = (float)i / (float)SITHFIRELIGHTTEST_STEPS_PER_SECOND;
            SithFirelightFlicker f;
            sithFirelight_Evaluate(seed, t, &f);

            TEST_ASSERT_TRUE(f.brightness >= 0.6f && f.brightness <= 1.120001f);
            TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, f.tint.x);
            TEST_ASSERT_TRUE(f.tint.y >= 0.0f && f.tint.y <= 1.000001f);
            TEST_ASSERT_TRUE(f.tint.z >= 0.0f && f.tint.z <= 1.000001f);
            TEST_ASSERT_TRUE(f.radius >= 0.849999f && f.radius <= 1.050001f);
            TEST_ASSERT_TRUE(fabsf(f.offset.x) <= 0.002001f);
            TEST_ASSERT_TRUE(fabsf(f.offset.y) <= 0.002001f);
            TEST_ASSERT_TRUE(fabsf(f.offset.z) <= 0.002001f);
            TEST_ASSERT_TRUE(sithFirelightTest_OffsetLength(&f.offset) <= 0.003001f);
        }
    }
}

TEST(sithFirelight, BetweenFrameStepsChangesStaySmall)
{
    for ( uint32_t seed = 1u; seed <= 8u; ++seed )
    {
        sithFirelightTest_AssertSmooth(seed, 0.0f,
            SITHFIRELIGHTTEST_SECONDS * SITHFIRELIGHTTEST_STEPS_PER_SECOND);
    }
}

TEST(sithFirelight, BrightnessIsNotPeriodicAtThreeQuartersOfASecond)
{
    const int numSteps = SITHFIRELIGHTTEST_SECONDS * SITHFIRELIGHTTEST_STEPS_PER_SECOND;
    const int shift = (int)(0.75f * (float)SITHFIRELIGHTTEST_STEPS_PER_SECOND);
    for ( uint32_t seed = 1u; seed <= 8u; ++seed )
    {
        double sumX = 0.0;
        double sumY = 0.0;
        double sumXX = 0.0;
        double sumYY = 0.0;
        double sumXY = 0.0;
        for ( int i = 0; i < numSteps; ++i )
        {
            SithFirelightFlicker x;
            SithFirelightFlicker y;
            sithFirelight_Evaluate(seed,
                (float)i / (float)SITHFIRELIGHTTEST_STEPS_PER_SECOND, &x);
            sithFirelight_Evaluate(seed,
                (float)(i + shift) / (float)SITHFIRELIGHTTEST_STEPS_PER_SECOND, &y);

            const double bx = (double)x.brightness;
            const double by = (double)y.brightness;
            sumX += bx;
            sumY += by;
            sumXX += bx * bx;
            sumYY += by * by;
            sumXY += bx * by;
        }

        const double n = (double)numSteps;
        const double meanX = sumX / n;
        const double meanY = sumY / n;
        const double varX = sumXX / n - meanX * meanX;
        const double varY = sumYY / n - meanY * meanY;
        const double cov = sumXY / n - meanX * meanY;
        const double denom = sqrt(varX * varY);
        const double correlation = denom > 0.0 ? cov / denom : 0.0;
        TEST_ASSERT_TRUE_MESSAGE(correlation < 0.5,
            "brightness correlates with itself 0.75 s later");
    }
}

TEST(sithFirelight, MeanBrightnessIsNearOneAndDipsHappenEachMinute)
{
    const int numSteps = SITHFIRELIGHTTEST_SECONDS * SITHFIRELIGHTTEST_STEPS_PER_SECOND;
    const int minuteSteps = 60 * SITHFIRELIGHTTEST_STEPS_PER_SECOND;
    for ( uint32_t seed = 1u; seed <= 8u; ++seed )
    {
        double sum = 0.0;
        for ( int i = 0; i < numSteps; ++i )
        {
            SithFirelightFlicker f;
            sithFirelight_Evaluate(seed,
                (float)i / (float)SITHFIRELIGHTTEST_STEPS_PER_SECOND, &f);
            sum += (double)f.brightness;
        }

        const double mean = sum / (double)numSteps;
        TEST_ASSERT_TRUE_MESSAGE(mean >= 0.93 && mean <= 1.03,
            "mean brightness outside 0.93..1.03");

        bool bFoundDip = false;
        for ( int i = 0; i < minuteSteps; ++i )
        {
            SithFirelightFlicker f;
            sithFirelight_Evaluate(seed,
                (float)i / (float)SITHFIRELIGHTTEST_STEPS_PER_SECOND, &f);
            if ( f.brightness < 0.85f )
            {
                bFoundDip = true;
                break;
            }
        }
        TEST_ASSERT_TRUE_MESSAGE(bFoundDip, "no dip below 0.85 in 60 s");
    }
}

TEST(sithFirelight, ValuesStaySmoothAfterTenHours)
{
    for ( uint32_t seed = 1u; seed <= 8u; ++seed )
    {
        sithFirelightTest_AssertSmooth(seed, 36000.0f,
            10 * SITHFIRELIGHTTEST_STEPS_PER_SECOND);
    }
}

TEST(sithFirelight, IsFlameMatchesTheTemplateElseTheOwnName)
{
    SithThing thing;
    SithThing templ;
    memset(&thing, 0, sizeof(thing));
    memset(&templ, 0, sizeof(templ));

    snprintf(thing.aName, sizeof(thing.aName), "%s", "zippo_glow");
    TEST_ASSERT_TRUE(sithFirelight_IsFlame(&thing));
    snprintf(thing.aName, sizeof(thing.aName), "%s", "ZIPPO_GLOW");
    TEST_ASSERT_TRUE(sithFirelight_IsFlame(&thing));
    snprintf(thing.aName, sizeof(thing.aName), "%s", "gen_torch");
    TEST_ASSERT_FALSE(sithFirelight_IsFlame(&thing));

    snprintf(templ.aName, sizeof(templ.aName), "%s", "Zippo_Glow");
    thing.pTemplate = &templ;
    snprintf(thing.aName, sizeof(thing.aName), "%s", "other");
    TEST_ASSERT_TRUE(sithFirelight_IsFlame(&thing));

    snprintf(templ.aName, sizeof(templ.aName), "%s", "not_flame");
    snprintf(thing.aName, sizeof(thing.aName), "%s", "zippo_glow");
    TEST_ASSERT_FALSE(sithFirelight_IsFlame(&thing));

    thing.pTemplate = NULL;
    TEST_ASSERT_TRUE(sithFirelight_IsFlame(&thing));
    TEST_ASSERT_FALSE(sithFirelight_IsFlame(NULL));
}

TEST(sithFirelight, ApplyOnlyChangesTheLightAndPositionCopies)
{
    SithThing thing;
    memset(&thing, 0, sizeof(thing));
    thing.signature = 0x12345678u;
    snprintf(thing.aName, sizeof(thing.aName), "%s", "zippo_glow");

    rdLight light;
    memset(&light, 0, sizeof(light));
    light.num = 7;
    light.type = 3;
    light.bEnabled = 1;
    light.direction.x = 0.1f;
    light.direction.y = 0.2f;
    light.direction.z = 0.3f;
    light.color.red = 1.0f;
    light.color.green = 0.9f;
    light.color.blue = 0.8f;
    light.color.alpha = 0.6f;
    light.minRadius = 0.6f;
    light.maxRadius = 1.1f;

    rdVector3 pos = { 1.0f, 2.0f, 3.0f };

    const bool savedFixedStep = sithTime_g_bFixedStep != 0;
    const float savedRenderTime = sithTime_g_secRenderGameTime;
    sithTime_g_bFixedStep = 1;
    sithTime_g_secRenderGameTime = 1.25f;

    SithThing savedThing;
    memcpy(&savedThing, &thing, sizeof(savedThing));

    // Off: nothing changes, even for a flame.
    sithFirelight_SetEnabled(false);
    rdLight savedLight = light;
    rdVector3 savedPos = pos;
    sithFirelight_Apply(&thing, &light, &pos);
    TEST_ASSERT_EQUAL_MEMORY(&savedLight, &light, sizeof(light));
    TEST_ASSERT_EQUAL_MEMORY(&savedPos, &pos, sizeof(pos));
    TEST_ASSERT_EQUAL_MEMORY(&savedThing, &thing, sizeof(thing));

    // On, but not a flame: nothing changes.
    snprintf(thing.aName, sizeof(thing.aName), "%s", "gen_torch");
    memcpy(&savedThing, &thing, sizeof(savedThing));
    savedLight = light;
    savedPos = pos;
    sithFirelight_SetEnabled(true);
    sithFirelight_Apply(&thing, &light, &pos);
    TEST_ASSERT_EQUAL_MEMORY(&savedLight, &light, sizeof(light));
    TEST_ASSERT_EQUAL_MEMORY(&savedPos, &pos, sizeof(pos));
    TEST_ASSERT_EQUAL_MEMORY(&savedThing, &thing, sizeof(thing));

    // On and a flame: only the light copy and the position copy change.
    snprintf(thing.aName, sizeof(thing.aName), "%s", "zippo_glow");
    memcpy(&savedThing, &thing, sizeof(savedThing));
    savedLight = light;
    savedPos = pos;
    sithFirelight_Apply(&thing, &light, &pos);

    TEST_ASSERT_EQUAL_MEMORY(&savedThing, &thing, sizeof(thing));
    TEST_ASSERT_TRUE(memcmp(&savedLight, &light, sizeof(light)) != 0);
    TEST_ASSERT_TRUE(memcmp(&savedPos, &pos, sizeof(pos)) != 0);

    TEST_ASSERT_EQUAL_INT(savedLight.num, light.num);
    TEST_ASSERT_EQUAL_INT(savedLight.type, light.type);
    TEST_ASSERT_EQUAL_INT(savedLight.bEnabled, light.bEnabled);
    TEST_ASSERT_EQUAL_FLOAT(savedLight.direction.x, light.direction.x);
    TEST_ASSERT_EQUAL_FLOAT(savedLight.direction.y, light.direction.y);
    TEST_ASSERT_EQUAL_FLOAT(savedLight.direction.z, light.direction.z);
    TEST_ASSERT_EQUAL_FLOAT(savedLight.color.alpha, light.color.alpha);

    SithFirelightFlicker expected;
    sithFirelight_Evaluate(thing.signature, sithTime_g_secRenderGameTime, &expected);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f,
        savedLight.color.red * expected.brightness * expected.tint.x, light.color.red);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f,
        savedLight.color.green * expected.brightness * expected.tint.y, light.color.green);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f,
        savedLight.color.blue * expected.brightness * expected.tint.z, light.color.blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, savedLight.minRadius * expected.radius, light.minRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, savedLight.maxRadius * expected.radius, light.maxRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, savedPos.x + expected.offset.x, pos.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, savedPos.y + expected.offset.y, pos.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, savedPos.z + expected.offset.z, pos.z);

    sithTime_g_bFixedStep = savedFixedStep ? 1 : 0;
    sithTime_g_secRenderGameTime = savedRenderTime;
    sithFirelight_SetEnabled(false);
}

TEST(sithFirelight, IsFlameMatchesOpenFlameModelsAndTheLighter)
{
    SithThing thing;
    SithThing templ;
    rdModel3 model;
    memset(&templ, 0, sizeof(templ));

    sithFirelightTest_SetupModelThing(&thing, &model, "gen_torch_flame.3do", 1u);
    TEST_ASSERT_TRUE(sithFirelight_IsFlame(&thing));

    sithFirelightTest_SetupModelThing(&thing, &model, "pyr_torch.3do", 1u);
    TEST_ASSERT_TRUE(sithFirelight_IsFlame(&thing));

    sithFirelightTest_SetupModelThing(&thing, &model, "gen_lantern_lit.3do", 1u);
    TEST_ASSERT_FALSE(sithFirelight_IsFlame(&thing));

    sithFirelightTest_SetupModelThing(&thing, &model, "sea_lamp_desk.3do", 1u);
    TEST_ASSERT_FALSE(sithFirelight_IsFlame(&thing));

    // No model pointer: the model name cannot make it a flame.
    sithFirelightTest_SetupModelThing(&thing, &model, "gen_torch_flame.3do", 1u);
    thing.renderData.data.pModel3 = NULL;
    TEST_ASSERT_FALSE(sithFirelight_IsFlame(&thing));

    // Another render type is not checked by model name.
    sithFirelightTest_SetupModelThing(&thing, &model, "gen_torch_flame.3do", 1u);
    thing.renderData.type = RD_THING_SPRITE3;
    TEST_ASSERT_FALSE(sithFirelight_IsFlame(&thing));

    // The lighter still matches by template name or by its own name.
    memset(&thing, 0, sizeof(thing));
    snprintf(thing.aName, sizeof(thing.aName), "%s", "zippo_glow");
    TEST_ASSERT_TRUE(sithFirelight_IsFlame(&thing));
    snprintf(templ.aName, sizeof(templ.aName), "%s", "Zippo_Glow");
    thing.pTemplate = &templ;
    snprintf(thing.aName, sizeof(thing.aName), "%s", "other");
    TEST_ASSERT_TRUE(sithFirelight_IsFlame(&thing));
}

TEST(sithFirelight, ApplyOnATorchChangesOnlyTheLightAndPositionCopies)
{
    SithThing thing;
    rdModel3 model;
    sithFirelightTest_SetupModelThing(&thing, &model, "gen_torch_flame.3do", 0x2468ACE0u);

    rdLight light;
    memset(&light, 0, sizeof(light));
    light.num = 3;
    light.type = 2;
    light.bEnabled = 1;
    light.direction.x = 0.4f;
    light.direction.y = 0.5f;
    light.direction.z = 0.6f;
    light.color.red = 0.9f;
    light.color.green = 0.7f;
    light.color.blue = 0.5f;
    light.color.alpha = 0.4f;
    light.minRadius = 0.5f;
    light.maxRadius = 0.9f;

    rdVector3 pos = { 2.0f, 3.0f, 4.0f };

    const bool savedFixedStep = sithTime_g_bFixedStep != 0;
    const float savedRenderTime = sithTime_g_secRenderGameTime;
    sithTime_g_bFixedStep = 1;
    sithTime_g_secRenderGameTime = 2.5f;

    SithThing savedThing;
    memcpy(&savedThing, &thing, sizeof(savedThing));
    const rdLight savedLight = light;
    const rdVector3 savedPos = pos;

    sithFirelight_SetEnabled(true);
    sithFirelight_Apply(&thing, &light, &pos);

    TEST_ASSERT_EQUAL_MEMORY(&savedThing, &thing, sizeof(thing));
    TEST_ASSERT_TRUE(memcmp(&savedLight, &light, sizeof(light)) != 0);
    TEST_ASSERT_TRUE(memcmp(&savedPos, &pos, sizeof(pos)) != 0);
    TEST_ASSERT_EQUAL_INT(savedLight.num, light.num);
    TEST_ASSERT_EQUAL_INT(savedLight.type, light.type);
    TEST_ASSERT_EQUAL_INT(savedLight.bEnabled, light.bEnabled);
    TEST_ASSERT_EQUAL_FLOAT(savedLight.direction.x, light.direction.x);
    TEST_ASSERT_EQUAL_FLOAT(savedLight.direction.y, light.direction.y);
    TEST_ASSERT_EQUAL_FLOAT(savedLight.direction.z, light.direction.z);
    TEST_ASSERT_EQUAL_FLOAT(savedLight.color.alpha, light.color.alpha);

    SithFirelightFlicker expected;
    sithFirelight_Evaluate(thing.signature, sithTime_g_secRenderGameTime, &expected);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f,
        savedLight.color.red * expected.brightness * expected.tint.x, light.color.red);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, savedPos.x + expected.offset.x, pos.x);

    sithTime_g_bFixedStep = savedFixedStep ? 1 : 0;
    sithTime_g_secRenderGameTime = savedRenderTime;
    sithFirelight_SetEnabled(false);
}

TEST(sithFirelight, ApplyEmitterOffAndNonFlamesAreBitIdentical)
{
    SithThing torch;
    SithThing lamp;
    rdModel3 torchModel;
    rdModel3 lampModel;
    sithFirelightTest_SetupModelThing(&torch, &torchModel, "gen_torch_flame.3do", 1u);
    sithFirelightTest_SetupModelThing(&lamp, &lampModel, "gen_lantern_lit.3do", 1u);

    const StdShadowEmitter baseline = { 1.0f, 2.0f, 3.0f, 1.0f, 0.5f };

    const bool savedFixedStep = sithTime_g_bFixedStep != 0;
    const float savedRenderTime = sithTime_g_secRenderGameTime;
    sithTime_g_bFixedStep = 1;
    sithTime_g_secRenderGameTime = 1.25f;

    StdShadowEmitter emitter = baseline;
    sithFirelight_SetEnabled(false);
    sithFirelight_ApplyEmitter(&torch, &emitter);
    TEST_ASSERT_EQUAL_MEMORY(&baseline, &emitter, sizeof(emitter));

    sithFirelight_SetEnabled(true);
    emitter = baseline;
    sithFirelight_ApplyEmitter(&lamp, &emitter);
    TEST_ASSERT_EQUAL_MEMORY(&baseline, &emitter, sizeof(emitter));

    emitter = baseline;
    sithFirelight_ApplyEmitter(NULL, &emitter);
    TEST_ASSERT_EQUAL_MEMORY(&baseline, &emitter, sizeof(emitter));

    sithFirelight_ApplyEmitter(&torch, NULL); // must not crash

    sithTime_g_bFixedStep = savedFixedStep ? 1 : 0;
    sithTime_g_secRenderGameTime = savedRenderTime;
    sithFirelight_SetEnabled(false);
}

TEST(sithFirelight, ApplyEmitterFlickersWithinLimitsOverSixtySeconds)
{
    SithThing torch;
    rdModel3 model;
    sithFirelightTest_SetupModelThing(&torch, &model, "pyr_torch.3do", 0x13579BDFu);

    const bool savedFixedStep = sithTime_g_bFixedStep != 0;
    const float savedRenderTime = sithTime_g_secRenderGameTime;
    sithTime_g_bFixedStep = 1;

    sithFirelight_SetEnabled(true);
    for ( uint32_t seed = 1u; seed <= 4u; ++seed )
    {
        torch.signature = seed;

        bool bSawPositionChange = false;
        bool bSawStrengthChange = false;
        const StdShadowEmitter baseline = { 1.0f, 2.0f, 3.0f, 1.0f, 0.5f };
        const StdShadowEmitter fullBaseline = { 1.0f, 2.0f, 3.0f, 1.0f, 1.0f };

        for ( int i = 0; i < 60 * SITHFIRELIGHTTEST_STEPS_PER_SECOND; ++i )
        {
            const float t = (float)i / (float)SITHFIRELIGHTTEST_STEPS_PER_SECOND;
            sithTime_g_secRenderGameTime = t;

            SithFirelightFlicker flicker;
            sithFirelight_Evaluate(torch.signature, t, &flicker);

            StdShadowEmitter emitter = baseline;
            sithFirelight_ApplyEmitter(&torch, &emitter);
            TEST_ASSERT_EQUAL_FLOAT(baseline.reach, emitter.reach);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, baseline.x + 2.0f * flicker.offset.x, emitter.x);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, baseline.y + 2.0f * flicker.offset.y, emitter.y);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, baseline.z + 2.0f * flicker.offset.z, emitter.z);
            TEST_ASSERT_TRUE(emitter.strength >= 0.0f && emitter.strength <= 1.0f);
            TEST_ASSERT_TRUE(emitter.strength <= baseline.strength * 1.12f + 1e-5f);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, baseline.strength * flicker.brightness,
                emitter.strength);
            if ( emitter.x != baseline.x || emitter.y != baseline.y
                || emitter.z != baseline.z )
            {
                bSawPositionChange = true;
            }
            if ( fabsf(emitter.strength - baseline.strength) > 1e-5f )
            {
                bSawStrengthChange = true;
            }

            // A stronger emitter still stays within 0..1 and never above its 1.12 ceiling.
            StdShadowEmitter fullEmitter = fullBaseline;
            sithFirelight_ApplyEmitter(&torch, &fullEmitter);
            TEST_ASSERT_TRUE(fullEmitter.strength >= 0.0f && fullEmitter.strength <= 1.0f);
            TEST_ASSERT_TRUE(fullEmitter.strength <= fullBaseline.strength * 1.12f + 1e-5f);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f,
                J3DMIN(fullBaseline.strength * flicker.brightness, 1.0f),
                fullEmitter.strength);
        }

        TEST_ASSERT_TRUE(bSawPositionChange);
        TEST_ASSERT_TRUE(bSawStrengthChange);
    }

    sithTime_g_bFixedStep = savedFixedStep ? 1 : 0;
    sithTime_g_secRenderGameTime = savedRenderTime;
    sithFirelight_SetEnabled(false);
}

TEST(sithFirelight, ApplyEmitterDiffersForTwoTorchSignatures)
{
    SithThing first;
    SithThing second;
    rdModel3 firstModel;
    rdModel3 secondModel;
    sithFirelightTest_SetupModelThing(&first, &firstModel, "gen_torch_flame.3do", 1u);
    sithFirelightTest_SetupModelThing(&second, &secondModel, "gen_torch_flame.3do", 2u);

    const bool savedFixedStep = sithTime_g_bFixedStep != 0;
    const float savedRenderTime = sithTime_g_secRenderGameTime;
    sithTime_g_bFixedStep = 1;
    sithFirelight_SetEnabled(true);

    bool bAnyDifference = false;
    for ( int i = 0; i < 64; ++i )
    {
        sithTime_g_secRenderGameTime = 0.37f * (float)i;
        const StdShadowEmitter baseline = { 1.0f, 2.0f, 3.0f, 1.0f, 0.5f };
        StdShadowEmitter a = baseline;
        StdShadowEmitter b = baseline;
        sithFirelight_ApplyEmitter(&first, &a);
        sithFirelight_ApplyEmitter(&second, &b);
        if ( memcmp(&a, &b, sizeof(a)) != 0 )
        {
            bAnyDifference = true;
        }
    }
    TEST_ASSERT_TRUE(bAnyDifference);

    sithTime_g_bFixedStep = savedFixedStep ? 1 : 0;
    sithTime_g_secRenderGameTime = savedRenderTime;
    sithFirelight_SetEnabled(false);
}

TEST_GROUP_RUNNER(sithFirelight)
{
    RUN_TEST_CASE(sithFirelight, SameInputGivesSameBytesAndSeedsDiffer);
    RUN_TEST_CASE(sithFirelight, ValuesStayInRangeOverTenMinutesForEightSeeds);
    RUN_TEST_CASE(sithFirelight, BetweenFrameStepsChangesStaySmall);
    RUN_TEST_CASE(sithFirelight, BrightnessIsNotPeriodicAtThreeQuartersOfASecond);
    RUN_TEST_CASE(sithFirelight, MeanBrightnessIsNearOneAndDipsHappenEachMinute);
    RUN_TEST_CASE(sithFirelight, ValuesStaySmoothAfterTenHours);
    RUN_TEST_CASE(sithFirelight, IsFlameMatchesTheTemplateElseTheOwnName);
    RUN_TEST_CASE(sithFirelight, ApplyOnlyChangesTheLightAndPositionCopies);
    RUN_TEST_CASE(sithFirelight, IsFlameMatchesOpenFlameModelsAndTheLighter);
    RUN_TEST_CASE(sithFirelight, ApplyOnATorchChangesOnlyTheLightAndPositionCopies);
    RUN_TEST_CASE(sithFirelight, ApplyEmitterOffAndNonFlamesAreBitIdentical);
    RUN_TEST_CASE(sithFirelight, ApplyEmitterFlickersWithinLimitsOverSixtySeconds);
    RUN_TEST_CASE(sithFirelight, ApplyEmitterDiffersForTwoTorchSignatures);
}
