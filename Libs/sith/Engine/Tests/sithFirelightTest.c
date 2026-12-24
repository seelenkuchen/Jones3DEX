// Added: tests of the lighter's realistic firelight flicker. The pure evaluation is checked over
// long runs for range, smoothness, seed independence, aperiodicity, mean brightness and dips; Apply
// is checked to change only the drawn light and position copies and never the thing.
#include <unity_fixture.h>

#include <rdroid/Math/rdVector.h>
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
}
