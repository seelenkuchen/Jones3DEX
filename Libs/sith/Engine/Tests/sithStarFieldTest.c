// Added: tests of the starry sky's data (ADR-0049): the star field, the twinkle, the smallest drawn
// size and the shooting stars.
#include <unity_fixture.h>

#include <sith/Engine/sithStarField.h>

#include <math.h>
#include <string.h>

#define SITHSTARFIELDTEST_DEG 0.017453292519943295

static double sithStarFieldTest_Dot(const rdVector3* pA, const rdVector3* pB)
{
    return (double)pA->x * pB->x + (double)pA->y * pB->y + (double)pA->z * pB->z;
}

TEST_GROUP(sithStarField);

TEST_SETUP(sithStarField)
{}

TEST_TEAR_DOWN(sithStarField)
{}

TEST(sithStarField, StarsStayInTheirRanges)
{
    const SithStar* aStars = sithStarField_GetStars();
    TEST_ASSERT_NOT_NULL(aStars);
    for ( size_t i = 0; i < SITHSTARFIELD_NUMSTARS; ++i )
    {
        const SithStar* pStar = &aStars[i];
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, (float)sithStarFieldTest_Dot(&pStar->dir, &pStar->dir));
        TEST_ASSERT_TRUE(pStar->dir.z >= (float)sin(SITHSTARFIELD_MINELEVATION * SITHSTARFIELDTEST_DEG) - 1e-6f);
        TEST_ASSERT_TRUE(pStar->brightness >= 0.0f && pStar->brightness <= 1.0f);
        TEST_ASSERT_TRUE(pStar->size >= SITHSTARFIELD_MINPIXELSIZE && pStar->size < 4.0f);
        TEST_ASSERT_TRUE(pStar->color.x > 0.6f && pStar->color.x <= 1.0f);
        TEST_ASSERT_TRUE(pStar->color.y > 0.6f && pStar->color.y <= 1.0f);
        TEST_ASSERT_TRUE(pStar->color.z > 0.6f && pStar->color.z <= 1.0f);
        TEST_ASSERT_TRUE(pStar->color.x == 1.0f || pStar->color.z == 1.0f);
        TEST_ASSERT_TRUE(pStar->twinkleDepth > 0.0f && pStar->twinkleDepth <= 0.36f);
    }
}

TEST(sithStarField, StarsAreAlwaysTheSame)
{
    const SithStar* aStars = sithStarField_GetStars();
    TEST_ASSERT_EQUAL_PTR(aStars, sithStarField_GetStars());

    size_t numEqual = 0;
    for ( size_t i = 1; i < SITHSTARFIELD_NUMSTARS; ++i )
    {
        if ( memcmp(&aStars[i].dir, &aStars[i - 1u].dir, sizeof(rdVector3)) == 0 )
        {
            ++numEqual;
        }
    }
    TEST_ASSERT_EQUAL_UINT(0u, numEqual);
}

TEST(sithStarField, FewBrightManyFaintAndDenserAtTheHorizon)
{
    const SithStar* aStars = sithStarField_GetStars();
    size_t numSmallest = 0;
    size_t numLargest  = 0;
    size_t numLow      = 0;
    size_t numHigh     = 0;
    size_t numWhite    = 0;
    double sumX = 0.0;
    double sumY = 0.0;
    for ( size_t i = 0; i < SITHSTARFIELD_NUMSTARS; ++i )
    {
        numSmallest += aStars[i].size < 1.6f;
        numLargest  += aStars[i].size > 3.0f;
        numWhite    += aStars[i].color.x == 1.0f && aStars[i].color.z == 1.0f;
        // Two bands of the same area on a sphere: heights 0 to 0.3 and 0.6 to 0.9.
        numLow      += aStars[i].dir.z >= 0.0f && aStars[i].dir.z < 0.3f;
        numHigh     += aStars[i].dir.z >= 0.6f && aStars[i].dir.z < 0.9f;
        sumX += aStars[i].dir.x;
        sumY += aStars[i].dir.y;
    }
    TEST_ASSERT_TRUE(numSmallest > SITHSTARFIELD_NUMSTARS / 2u);
    TEST_ASSERT_TRUE(numLargest > 20u && numLargest < SITHSTARFIELD_NUMSTARS / 20u);
    TEST_ASSERT_TRUE(numWhite > SITHSTARFIELD_NUMSTARS / 2u && numWhite < SITHSTARFIELD_NUMSTARS * 3u / 4u);
    TEST_ASSERT_TRUE(numLow * 4u > numHigh * 5u);
    // Even all around.
    TEST_ASSERT_TRUE(fabs(sumX) < 0.05 * SITHSTARFIELD_NUMSTARS);
    TEST_ASSERT_TRUE(fabs(sumY) < 0.05 * SITHSTARFIELD_NUMSTARS);
}

TEST(sithStarField, StarsFadeAtTheHorizon)
{
    const SithStar* aStars = sithStarField_GetStars();
    size_t numLow = 0;
    for ( size_t i = 0; i < SITHSTARFIELD_NUMSTARS; ++i )
    {
        if ( aStars[i].dir.z < (float)sin(-2.0 * SITHSTARFIELDTEST_DEG) )
        {
            ++numLow;
            TEST_ASSERT_TRUE(aStars[i].brightness < 0.1f);
        }
        else if ( aStars[i].dir.z > (float)sin(12.0 * SITHSTARFIELDTEST_DEG) )
        {
            TEST_ASSERT_TRUE(aStars[i].brightness > 0.25f);
        }
    }
    TEST_ASSERT_TRUE(numLow > 10u);
}

TEST(sithStarField, TwinkleIsSlowBoundedAndStrongerLow)
{
    const SithStar* aStars = sithStarField_GetStars();
    double lowDepth  = 0.0;
    double highDepth = 1.0;
    for ( size_t i = 0; i < SITHSTARFIELD_NUMSTARS; i += 16u )
    {
        const SithStar* pStar = &aStars[i];
        if ( pStar->dir.z < 0.05f )
        {
            lowDepth = fmax(lowDepth, pStar->twinkleDepth);
        }
        if ( pStar->dir.z > 0.7f )
        {
            highDepth = fmin(highDepth, pStar->twinkleDepth);
        }

        float prev = sithStarField_GetTwinkle(pStar, 1000.0);
        TEST_ASSERT_EQUAL_FLOAT(prev, sithStarField_GetTwinkle(pStar, 1000.0));
        for ( int step = 1; step <= 600; ++step )
        {
            const float cur = sithStarField_GetTwinkle(pStar, 1000.0 + step / 60.0);
            TEST_ASSERT_TRUE(cur <= 1.0f && cur >= 1.0f - pStar->twinkleDepth - 1e-6f);
            TEST_ASSERT_TRUE(fabsf(cur - prev) < 0.02f);
            prev = cur;
        }
    }
    TEST_ASSERT_TRUE(lowDepth > 3.0 * highDepth);
}

TEST(sithStarField, SizeFollowsTheHeightAndKeepsItsLight)
{
    float scale = 0.0f;
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 3.0f, sithStarField_FitSize(3.0f, 1440.0f, &scale));
    TEST_ASSERT_EQUAL_FLOAT(1.0f, scale);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 6.0f, sithStarField_FitSize(3.0f, 2880.0f, &scale));
    TEST_ASSERT_EQUAL_FLOAT(1.0f, scale);

    // 480 lines: 1 pixel wide, raised to the floor, with the same width squared times brightness.
    const float width = sithStarField_FitSize(3.0f, 480.0f, &scale);
    TEST_ASSERT_EQUAL_FLOAT(SITHSTARFIELD_MINPIXELSIZE, width);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, width * width * scale);

    TEST_ASSERT_EQUAL_FLOAT(SITHSTARFIELD_MINPIXELSIZE, sithStarField_FitSize(3.0f, 0.0f, &scale));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, scale);
}

TEST(sithStarField, ShootingStarsComeEvery8To18SecondsAndLiveAboutOne)
{
    const double step  = 0.01;
    double lastStart   = -1.0;
    double curStart    = 0.0;
    bool bWasActive    = false;
    size_t numStreaks  = 0;
    double minInterval = 1000.0;
    double maxInterval = 0.0;
    for ( int i = 0; i < 200000; ++i ) // 2000 s
    {
        const double t = i * step;
        SithShootingStar streak;
        const bool bActive = sithStarField_GetShootingStar(t, &streak);
        if ( bActive && !bWasActive )
        {
            curStart = t;
            if ( lastStart >= 0.0 )
            {
                minInterval = fmin(minInterval, t - lastStart);
                maxInterval = fmax(maxInterval, t - lastStart);
            }
            lastStart = t;
            ++numStreaks;
        }
        else if ( !bActive && bWasActive )
        {
            TEST_ASSERT_TRUE(t - curStart > 0.78 && t - curStart < 1.33);
        }
        bWasActive = bActive;
    }
    TEST_ASSERT_TRUE(numStreaks >= 150u && numStreaks <= 156u);
    TEST_ASSERT_TRUE(minInterval >= 8.0 - step && minInterval < 10.0);
    TEST_ASSERT_TRUE(maxInterval <= 18.0 + step && maxInterval > 16.0);
}

TEST(sithStarField, ShootingStarFallsAtAShallowAngleAndFades)
{
    size_t numChecked = 0;
    float lastTail = 0.0f;
    float lastHead = 0.0f;
    float peak     = 0.0f;
    bool bWasActive = false;
    for ( int i = 0; i < 100000; ++i )
    {
        SithShootingStar streak;
        SithShootingStar again;
        const double t = i * 0.01;
        const bool bActive = sithStarField_GetShootingStar(t, &streak);
        if ( bActive )
        {
            TEST_ASSERT_TRUE(sithStarField_GetShootingStar(t, &again));
            TEST_ASSERT_EQUAL_MEMORY(&streak, &again, sizeof(streak));
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, (float)sithStarFieldTest_Dot(&streak.startDir, &streak.startDir));
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, (float)sithStarFieldTest_Dot(&streak.travelDir, &streak.travelDir));
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, (float)sithStarFieldTest_Dot(&streak.startDir, &streak.travelDir));
            TEST_ASSERT_TRUE(streak.travelDir.z < 0.0f && streak.travelDir.z > -0.54f);
            TEST_ASSERT_TRUE(streak.tailAngle >= 0.0f && streak.tailAngle <= streak.headAngle);
            TEST_ASSERT_TRUE(streak.brightness >= 0.0f && streak.brightness <= 1.0f);

            rdVector3 dir;
            sithStarField_GetPathDir(&streak, streak.headAngle, &dir);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, (float)sithStarFieldTest_Dot(&dir, &dir));
            TEST_ASSERT_TRUE(dir.z > 0.15f); // never down to the horizon

            if ( bWasActive )
            {
                TEST_ASSERT_TRUE(streak.headAngle > lastHead && streak.tailAngle >= lastTail);
            }
            else
            {
                TEST_ASSERT_TRUE(streak.brightness < 0.05f);
                peak = 0.0f;
                ++numChecked;
            }
            lastHead = streak.headAngle;
            lastTail = streak.tailAngle;
            peak     = fmaxf(peak, streak.brightness);
        }
        else if ( bWasActive )
        {
            TEST_ASSERT_TRUE(peak > 0.95f);
        }
        bWasActive = bActive;
    }
    TEST_ASSERT_TRUE(numChecked > 70u);
}

TEST(sithStarField, NoShootingStarBeforeTimeStarts)
{
    SithShootingStar streak;
    TEST_ASSERT_FALSE(sithStarField_GetShootingStar(-1.0, &streak));
    TEST_ASSERT_FALSE(sithStarField_GetShootingStar((double)NAN, &streak));
}

TEST_GROUP_RUNNER(sithStarField)
{
    RUN_TEST_CASE(sithStarField, StarsStayInTheirRanges);
    RUN_TEST_CASE(sithStarField, StarsAreAlwaysTheSame);
    RUN_TEST_CASE(sithStarField, FewBrightManyFaintAndDenserAtTheHorizon);
    RUN_TEST_CASE(sithStarField, StarsFadeAtTheHorizon);
    RUN_TEST_CASE(sithStarField, TwinkleIsSlowBoundedAndStrongerLow);
    RUN_TEST_CASE(sithStarField, SizeFollowsTheHeightAndKeepsItsLight);
    RUN_TEST_CASE(sithStarField, ShootingStarsComeEvery8To18SecondsAndLiveAboutOne);
    RUN_TEST_CASE(sithStarField, ShootingStarFallsAtAShallowAngleAndFades);
    RUN_TEST_CASE(sithStarField, NoShootingStarBeforeTimeStarts);
}
