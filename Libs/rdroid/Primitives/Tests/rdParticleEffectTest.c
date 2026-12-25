#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <rdroid/Primitives/rdParticleEffect.h>
#include <std/General/stdUtil.h>

TEST_GROUP(rdParticleEffect);

TEST_SETUP(rdParticleEffect)
{
}

TEST_TEAR_DOWN(rdParticleEffect)
{
}

static rdParticleStyle rdParticleEffectTest_MakeStyle(rdParticleMotion motion)
{
    rdParticleStyle style = { 0 };
    style.motion     = motion;
    style.countScale = 1.0f;
    style.minRadius  = 0.5f;
    style.maxRadius  = 2.0f;
    style.minSpeed   = 1.0f;
    style.maxSpeed   = 4.0f;
    style.drag       = 0.5f;
    style.gravity    = 4.0f;
    style.swayRadius = 1.0f;
    style.swayRate   = 1.5f;
    style.minLife    = 0.5f;
    style.maxLife    = 1.0f;
    style.minSize    = 0.5f;
    style.maxSize    = 2.0f;

    for ( size_t i = 0; i < STD_ARRAYLEN(style.aSizeCurve); ++i )
    {
        style.aSizeCurve[i] = 1.0f;
        style.aColorCurve[i] = (rdVector4){ 1.0f, 1.0f, 1.0f, 1.0f };
    }
    return style;
}

static rdParticleStyle rdParticleEffectTest_MakeExactStyle(rdParticleMotion motion)
{
    rdParticleStyle style = rdParticleEffectTest_MakeStyle(motion);
    style.drag       = 0.0f;
    style.gravity    = 0.0f;
    style.swayRadius = 0.0f;
    style.swayRate   = 1.0f;
    style.minRadius  = 2.0f;
    style.maxRadius  = 2.0f;
    style.minSpeed   = 4.0f;
    style.maxSpeed   = 4.0f;
    style.minLife    = 1.0f;
    style.maxLife    = 1.0f;
    style.minSize    = 1.0f;
    style.maxSize    = 1.0f;
    return style;
}

static float rdParticleEffectTest_Length(const rdVector3* pVec)
{
    return sqrtf(pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z);
}

TEST(rdParticleEffect, DeterministicAndDistinctForSeedAndIndex)
{
    rdParticleStyle style = rdParticleEffectTest_MakeStyle(RDPARTICLE_MOTION_BURST);
    rdParticleState first, second, otherSeed, otherIndex;

    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 123u, 7u, 2.0f, 0.75f, 2.0f, &first));
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 123u, 7u, 2.0f, 0.75f, 2.0f, &second));
    TEST_ASSERT_EQUAL_MEMORY(&first, &second, sizeof(first));

    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 124u, 7u, 2.0f, 0.75f, 2.0f, &otherSeed));
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 123u, 8u, 2.0f, 0.75f, 2.0f, &otherIndex));

    TEST_ASSERT_TRUE(memcmp(&first.pos, &otherSeed.pos, sizeof(first.pos)) != 0);
    TEST_ASSERT_TRUE(memcmp(&first.pos, &otherIndex.pos, sizeof(first.pos)) != 0);
}

TEST(rdParticleEffect, BurstExactValuesWithAndWithoutDragAndGravity)
{
    rdParticleStyle style = rdParticleEffectTest_MakeExactStyle(RDPARTICLE_MOTION_BURST);
    rdParticleState atStart, state;

    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 5u, 3u, 2.0f, 0.0f, 2.0f, &atStart));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, rdParticleEffectTest_Length(&atStart.pos));

    // No drag: distance = radius + speed * age = 2 + 4 * 1.5 = 8.
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 5u, 3u, 2.0f, 1.5f, 2.0f, &state));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 8.0f, rdParticleEffectTest_Length(&state.pos));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.x * 4.0f, state.pos.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.y * 4.0f, state.pos.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.z * 4.0f, state.pos.z);

    // With drag: travel = (1 - exp(-drag * age)) / drag.
    style.drag = 2.0f;
    const float dragAge = 1.0f;
    const float dragTravel = (1.0f - expf(-style.drag * dragAge)) / style.drag;
    const float dragDistance = 2.0f + 4.0f * dragTravel;
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 5u, 3u, 2.0f, dragAge, 2.0f, &state));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, dragDistance, rdParticleEffectTest_Length(&state.pos));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, atStart.pos.x * (dragDistance / 2.0f), state.pos.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, atStart.pos.y * (dragDistance / 2.0f), state.pos.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, atStart.pos.z * (dragDistance / 2.0f), state.pos.z);

    // Gravity: z -= gravity * age^2 / 2 = 10 * 1.5^2 / 2 = 11.25.
    style.drag    = 0.0f;
    style.gravity = 10.0f;
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 5u, 3u, 2.0f, 1.5f, 2.0f, &state));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.x * 4.0f, state.pos.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.y * 4.0f, state.pos.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.z * 4.0f - 11.25f, state.pos.z);
}

TEST(rdParticleEffect, SizeAndColorCurvesAtBothEndsAndMidpoint)
{
    rdParticleStyle style = rdParticleEffectTest_MakeExactStyle(RDPARTICLE_MOTION_BURST);
    style.minRadius = 1.0f;
    style.maxRadius = 1.0f;
    style.minSpeed  = 0.0f;
    style.maxSpeed  = 0.0f;
    style.aSizeCurve[0] = 1.0f;
    style.aSizeCurve[1] = 2.0f;
    style.aSizeCurve[2] = 4.0f;
    style.aSizeCurve[3] = 8.0f;
    style.aColorCurve[0] = (rdVector4){ 0.1f, 0.2f, 0.3f, 0.4f };
    style.aColorCurve[1] = (rdVector4){ 0.2f, 0.3f, 0.4f, 0.5f };
    style.aColorCurve[2] = (rdVector4){ 0.6f, 0.7f, 0.8f, 0.9f };
    style.aColorCurve[3] = (rdVector4){ 0.9f, 0.8f, 0.7f, 0.6f };

    rdParticleState state;
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 9u, 2u, 2.0f, 0.0f, 1.0f, &state));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, state.size);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.1f, state.color.red);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.2f, state.color.green);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.3f, state.color.blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.4f, state.color.alpha);

    // Halfway through the life is halfway between curve points 1/3 and 2/3.
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 9u, 2u, 2.0f, 0.5f, 1.0f, &state));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 6.0f, state.size);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.4f, state.color.red);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.5f, state.color.green);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.6f, state.color.blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.7f, state.color.alpha);

    // Just before the end of life the curve is at its last point.
    float nearEnd = nextafterf(1.0f, 0.0f);
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 9u, 2u, 2.0f, nearEnd, 1.0f, &state));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 16.0f, state.size);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.9f, state.color.red);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.8f, state.color.green);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.7f, state.color.blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.6f, state.color.alpha);
}

static void rdParticleEffectTest_AssertBoundedCloud(rdParticleMotion motion)
{
    rdParticleStyle style = rdParticleEffectTest_MakeStyle(motion);
    style.aSizeCurve[0]  = 0.5f;
    style.aSizeCurve[1]  = 1.0f;
    style.aSizeCurve[2]  = 2.0f;
    style.aSizeCurve[3]  = 0.25f;
    style.aColorCurve[0] = (rdVector4){ 0.0f, 0.25f, 0.5f, 1.0f };
    style.aColorCurve[1] = (rdVector4){ 0.5f, 0.75f, 1.0f, 0.75f };
    style.aColorCurve[2] = (rdVector4){ 1.0f, 0.5f, 0.25f, 0.5f };
    style.aColorCurve[3] = (rdVector4){ 0.25f, 0.0f, 1.0f, 0.0f };

    const float secLife = 2.0f;
    const size_t count = rdParticleEffect_GetCount(&style, RDPARTICLEEFFECT_MAXPARTICLES);
    TEST_ASSERT_EQUAL_size_t(RDPARTICLEEFFECT_MAXPARTICLES, count);

    for ( size_t step = 0; step <= 10; ++step )
    {
        float secAge = secLife * (float)step / 10.0f;
        float reach  = rdParticleEffect_GetReach(&style, secAge);
        TEST_ASSERT_TRUE(isfinite(reach));

        for ( size_t index = 0; index < count; ++index )
        {
            rdParticleState state;
            if ( !rdParticleEffect_Evaluate(&style, 77u, index, 2.5f, secAge, secLife, &state) )
            {
                continue;
            }

            TEST_ASSERT_TRUE(isfinite(state.pos.x));
            TEST_ASSERT_TRUE(isfinite(state.pos.y));
            TEST_ASSERT_TRUE(isfinite(state.pos.z));
            TEST_ASSERT_TRUE(isfinite(state.size));
            TEST_ASSERT_TRUE(isfinite(state.color.red));
            TEST_ASSERT_TRUE(isfinite(state.color.green));
            TEST_ASSERT_TRUE(isfinite(state.color.blue));
            TEST_ASSERT_TRUE(isfinite(state.color.alpha));

            TEST_ASSERT_TRUE(state.color.red >= 0.0f && state.color.red <= 1.0f);
            TEST_ASSERT_TRUE(state.color.green >= 0.0f && state.color.green <= 1.0f);
            TEST_ASSERT_TRUE(state.color.blue >= 0.0f && state.color.blue <= 1.0f);
            TEST_ASSERT_TRUE(state.color.alpha >= 0.0f && state.color.alpha <= 1.0f);

            float distance = rdParticleEffectTest_Length(&state.pos);
            TEST_ASSERT_TRUE(distance <= reach + 1e-4f * (1.0f + reach));
        }
    }
}

TEST(rdParticleEffect, ReachBoundsEveryParticleAndValuesAreValid)
{
    rdParticleEffectTest_AssertBoundedCloud(RDPARTICLE_MOTION_BURST);
    rdParticleEffectTest_AssertBoundedCloud(RDPARTICLE_MOTION_DRIFT);
}

TEST(rdParticleEffect, DirectionMeanIsNearZeroOnEachAxis)
{
    rdParticleStyle style = rdParticleEffectTest_MakeExactStyle(RDPARTICLE_MOTION_BURST);
    style.minRadius = 1.0f;
    style.maxRadius = 1.0f;
    style.minSpeed  = 0.0f;
    style.maxSpeed  = 0.0f;

    double sumX = 0.0;
    double sumY = 0.0;
    double sumZ = 0.0;
    for ( size_t index = 0; index < RDPARTICLEEFFECT_MAXPARTICLES; ++index )
    {
        rdParticleState state;
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 42u, index, 1.0f, 0.0f, 1.0f, &state));
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, rdParticleEffectTest_Length(&state.pos));
        sumX += state.pos.x;
        sumY += state.pos.y;
        sumZ += state.pos.z;
    }

    const double invCount = 1.0 / (double)RDPARTICLEEFFECT_MAXPARTICLES;
    TEST_ASSERT_TRUE(fabs(sumX * invCount) < 0.1);
    TEST_ASSERT_TRUE(fabs(sumY * invCount) < 0.1);
    TEST_ASSERT_TRUE(fabs(sumZ * invCount) < 0.1);
}

TEST(rdParticleEffect, LifeLimitsAndBadInputsLeaveOutputUntouched)
{
    rdParticleStyle style = rdParticleEffectTest_MakeExactStyle(RDPARTICLE_MOTION_BURST);
    style.minLife = 0.5f;
    style.maxLife = 0.5f;

    rdParticleState sentinel;
    memset(&sentinel, 0xA5, sizeof(sentinel));
    rdParticleState out;

    // secLife 2 * 0.5 = particle life 1.
    out = sentinel;
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, nextafterf(1.0f, 0.0f), 2.0f, &out));
    TEST_ASSERT_TRUE(memcmp(&sentinel, &out, sizeof(out)) != 0);

    out = sentinel;
    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, 1.0f, 2.0f, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));
    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, 1.5f, 2.0f, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));

    out = sentinel;
    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(NULL, 1u, 0u, 1.0f, 0.5f, 2.0f, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));

    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, 0.5f, 2.0f, NULL));

    out = sentinel;
    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, 0.5f, 0.0f, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));
    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, 0.5f, -1.0f, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));
    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, 0.5f, NAN, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));
    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, 0.5f, INFINITY, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));

    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, -0.1f, 2.0f, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));
    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, NAN, 2.0f, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));
    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, INFINITY, 2.0f, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));
    TEST_ASSERT_FALSE(rdParticleEffect_Evaluate(&style, 1u, 0u, 1.0f, -INFINITY, 2.0f, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));
}

TEST(rdParticleEffect, CountRoundsAndClamps)
{
    rdParticleStyle style = rdParticleEffectTest_MakeExactStyle(RDPARTICLE_MOTION_BURST);

    TEST_ASSERT_EQUAL_size_t(0u, rdParticleEffect_GetCount(NULL, 100u));

    style.countScale = 0.0f;
    TEST_ASSERT_EQUAL_size_t(0u, rdParticleEffect_GetCount(&style, 100u));
    TEST_ASSERT_EQUAL_size_t(0u, rdParticleEffect_GetCount(&style, 0u));

    style.countScale = -1.0f;
    TEST_ASSERT_EQUAL_size_t(0u, rdParticleEffect_GetCount(&style, 100u));

    style.countScale = 0.25f;
    TEST_ASSERT_EQUAL_size_t(3u, rdParticleEffect_GetCount(&style, 10u));
    style.countScale = 0.5f;
    TEST_ASSERT_EQUAL_size_t(4u, rdParticleEffect_GetCount(&style, 7u));
    style.countScale = 1.0f;
    TEST_ASSERT_EQUAL_size_t(1024u, rdParticleEffect_GetCount(&style, 1024u));
    TEST_ASSERT_EQUAL_size_t(0u, rdParticleEffect_GetCount(&style, 0u));

    style.countScale = 2.0f;
    TEST_ASSERT_EQUAL_size_t(RDPARTICLEEFFECT_MAXPARTICLES, rdParticleEffect_GetCount(&style, 1000u));
    style.countScale = 1000.0f;
    TEST_ASSERT_EQUAL_size_t(RDPARTICLEEFFECT_MAXPARTICLES, rdParticleEffect_GetCount(&style, 1000000u));
}

TEST(rdParticleEffect, HashSeparatesNeighbouringSeedsAndIndices)
{
    rdParticleStyle style = rdParticleEffectTest_MakeExactStyle(RDPARTICLE_MOTION_BURST);
    style.minRadius = 1.0f;
    style.maxRadius = 1.0f;
    style.minSpeed  = 0.0f;
    style.maxSpeed  = 0.0f;

    rdVector3 aPositions[8u * 128u];
    size_t posIndex = 0;
    for ( uint32_t seed = 1000u; seed < 1008u; ++seed )
    {
        for ( size_t index = 0; index < 128u; ++index )
        {
            rdParticleState state;
            TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, seed, index, 1.0f, 0.0f, 1.0f, &state));
            aPositions[posIndex++] = state.pos;
        }
    }
    TEST_ASSERT_EQUAL_size_t(STD_ARRAYLEN(aPositions), posIndex);

    for ( size_t i = 0; i < posIndex; ++i )
    {
        for ( size_t j = i + 1; j < posIndex; ++j )
        {
            if ( memcmp(&aPositions[i], &aPositions[j], sizeof(rdVector3)) == 0 )
            {
                TEST_FAIL_MESSAGE("Two particle positions are equal for neighbouring seed/index pairs");
            }
        }
    }

    double sumX = 0.0;
    double sumY = 0.0;
    double sumZ = 0.0;
    for ( uint32_t seed = 1000u; seed <= 2023u; ++seed )
    {
        rdParticleState state;
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, seed, 0u, 1.0f, 0.0f, 1.0f, &state));
        sumX += state.pos.x;
        sumY += state.pos.y;
        sumZ += state.pos.z;
    }

    const double invCount = 1.0 / 1024.0;
    const double meanX    = sumX * invCount;
    const double meanY    = sumY * invCount;
    const double meanZ    = sumZ * invCount;
    TEST_ASSERT_TRUE(sqrt(meanX * meanX + meanY * meanY + meanZ * meanZ) < 0.1);
}

TEST(rdParticleEffect, DriftStartsAtStartRadiusAndFallsByGravity)
{
    rdParticleStyle style = rdParticleEffectTest_MakeExactStyle(RDPARTICLE_MOTION_DRIFT);
    const float aSwayRadii[] = { 0.0f, 0.5f, 3.0f };
    for ( size_t s = 0; s < STD_ARRAYLEN(aSwayRadii); ++s )
    {
        rdParticleStyle swayStyle = style;
        swayStyle.swayRadius = aSwayRadii[s];
        for ( size_t index = 0; index < 8u; ++index )
        {
            rdParticleState state;
            TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&swayStyle, 17u, index, 1.0f, 0.0f, 2.0f, &state));
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, rdParticleEffectTest_Length(&state.pos));
        }
    }

    rdParticleStyle fallStyle = style;
    fallStyle.gravity    = 2.0f;
    fallStyle.swayRadius = 0.0f;

    rdParticleState atStart, atHalf, atOne;
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&fallStyle, 23u, 4u, 1.0f, 0.0f, 2.0f, &atStart));
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&fallStyle, 23u, 4u, 1.0f, 0.5f, 2.0f, &atHalf));
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&fallStyle, 23u, 4u, 1.0f, 1.0f, 2.0f, &atOne));

    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.x, atHalf.pos.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.y, atHalf.pos.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.z - 0.25f, atHalf.pos.z);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.x, atOne.pos.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.y, atOne.pos.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, atStart.pos.z - 1.0f, atOne.pos.z);
}

TEST(rdParticleEffect, DriftSwayStaysWithinLimitAndStartsMoving)
{
    rdParticleStyle style = rdParticleEffectTest_MakeExactStyle(RDPARTICLE_MOTION_DRIFT);
    style.gravity    = 0.0f;
    style.swayRadius = 0.5f;
    style.swayRate   = 1.0f;

    const float aAges[] = { 0.0f, 0.125f, 0.25f, 0.5f, 1.0f, 1.5f };
    for ( size_t index = 0; index < RDPARTICLEEFFECT_MAXPARTICLES; ++index )
    {
        rdParticleState start;
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 31u, index, 1.0f, 0.0f, 2.0f, &start));

        for ( size_t a = 0; a < STD_ARRAYLEN(aAges); ++a )
        {
            rdParticleState state;
            TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 31u, index, 1.0f, aAges[a], 2.0f, &state));

            float offsetX = state.pos.x - start.pos.x;
            float offsetY = state.pos.y - start.pos.y;
            float offset  = sqrtf(offsetX * offsetX + offsetY * offsetY);
            TEST_ASSERT_TRUE(offset <= 1.0f + 1e-4f);
        }

        rdParticleState quarter;
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 31u, index, 1.0f, 0.25f, 2.0f, &quarter));
        float quarterX = quarter.pos.x - start.pos.x;
        float quarterY = quarter.pos.y - start.pos.y;
        TEST_ASSERT_TRUE(sqrtf(quarterX * quarterX + quarterY * quarterY) > 1e-3f);
    }
}

TEST(rdParticleEffect, DriftFillsTheVolumeEvenly)
{
    rdParticleStyle style = rdParticleEffectTest_MakeExactStyle(RDPARTICLE_MOTION_DRIFT);
    style.minRadius  = 0.0f;
    style.maxRadius  = 1.0f;
    style.gravity    = 0.0f;
    style.swayRadius = 0.0f;

    size_t beyond = 0;
    for ( size_t index = 0; index < RDPARTICLEEFFECT_MAXPARTICLES; ++index )
    {
        rdParticleState state;
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 37u, index, 1.0f, 0.0f, 2.0f, &state));
        if ( rdParticleEffectTest_Length(&state.pos) > 0.7937f )
        {
            ++beyond;
        }
    }

    const double fraction = (double)beyond / (double)RDPARTICLEEFFECT_MAXPARTICLES;
    TEST_ASSERT_TRUE(fraction >= 0.45 && fraction <= 0.55);
}

TEST(rdParticleEffect, SpinTurnsOnlyWhenEnabledAndStaysLinear)
{
    const float twoPi = 6.28318530717958647692f;
    const float pi    = 3.14159265358979323846f;

    rdParticleStyle stillStyle = rdParticleEffectTest_MakeStyle(RDPARTICLE_MOTION_BURST);
    stillStyle.maxSpin = 0.0f;
    for ( size_t index = 0; index < 256u; ++index )
    {
        rdParticleState state;
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&stillStyle, 99u, index, 2.0f, 0.4f, 2.0f, &state));
        TEST_ASSERT_EQUAL_FLOAT(0.0f, state.angle);
    }

    rdParticleStyle negativeStyle = stillStyle;
    negativeStyle.maxSpin = -1.0f;
    rdParticleState negativeState;
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&negativeStyle, 99u, 5u, 2.0f, 0.4f, 2.0f, &negativeState));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, negativeState.angle);

    rdParticleStyle spinStyle = stillStyle;
    spinStyle.maxSpin = 0.25f;

    float aAngles[16];
    for ( size_t index = 0; index < STD_ARRAYLEN(aAngles); ++index )
    {
        rdParticleState state;
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&spinStyle, 99u, index, 2.0f, 0.4f, 2.0f, &state));
        TEST_ASSERT_TRUE(fabsf(state.angle) < twoPi);
        aAngles[index] = state.angle;
    }
    for ( size_t i = 0; i < STD_ARRAYLEN(aAngles); ++i )
    {
        for ( size_t j = i + 1u; j < STD_ARRAYLEN(aAngles); ++j )
        {
            TEST_ASSERT_TRUE(aAngles[i] != aAngles[j]);
        }
    }

    // Deterministic for the same seed and index.
    rdParticleState first, second;
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&spinStyle, 99u, 3u, 2.0f, 0.4f, 2.0f, &first));
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&spinStyle, 99u, 3u, 2.0f, 0.4f, 2.0f, &second));
    TEST_ASSERT_EQUAL_FLOAT(first.angle, second.angle);

    // Linear in age with the per-particle rate within [-maxSpin, maxSpin] turns/s.
    const float age0    = 0.0f;
    const float ageDt   = 0.2f;
    const float ageLate = 0.7f;
    rdParticleState at0, atDt, atLate;
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&spinStyle, 99u, 3u, 2.0f, age0, 2.0f, &at0));
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&spinStyle, 99u, 3u, 2.0f, ageDt, 2.0f, &atDt));
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&spinStyle, 99u, 3u, 2.0f, ageLate, 2.0f, &atLate));

    float delta = atDt.angle - at0.angle;
    delta = fmodf(delta, twoPi);
    if ( delta > pi )
    {
        delta -= twoPi;
    }
    else if ( delta < -pi )
    {
        delta += twoPi;
    }
    TEST_ASSERT_TRUE(fabsf(delta) <= spinStyle.maxSpin * twoPi * ageDt + 1e-4f);

    const float expectedLate = fmodf(at0.angle + delta * (ageLate / ageDt), twoPi);
    float lateDiff = atLate.angle - expectedLate;
    lateDiff = fmodf(lateDiff, twoPi);
    if ( lateDiff > pi )
    {
        lateDiff -= twoPi;
    }
    else if ( lateDiff < -pi )
    {
        lateDiff += twoPi;
    }
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, lateDiff);

    // Position, size and colour are unchanged from the same style without spin.
    for ( size_t index = 0; index < 8u; ++index )
    {
        rdParticleState still, spun;
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&stillStyle, 123u, index, 2.0f, 0.3f, 2.0f, &still));
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&spinStyle, 123u, index, 2.0f, 0.3f, 2.0f, &spun));
        TEST_ASSERT_EQUAL_MEMORY(&still.pos, &spun.pos, sizeof(still.pos));
        TEST_ASSERT_EQUAL_MEMORY(&still.size, &spun.size, sizeof(still.size));
        TEST_ASSERT_EQUAL_MEMORY(&still.color, &spun.color, sizeof(still.color));
    }
}

TEST(rdParticleEffect, RingFliesOutwardFlatAcrossQuadrantsWithinReach)
{
    rdParticleStyle style = rdParticleEffectTest_MakeStyle(RDPARTICLE_MOTION_RING);
    style.gravity = 0.0f;

    bool aQuadrants[4] = { false, false, false, false };
    for ( size_t index = 0; index < 256u; ++index )
    {
        rdParticleState state, repeat;
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 777u, index, 2.0f, 0.5f, 2.0f, &state));
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 777u, index, 2.0f, 0.5f, 2.0f, &repeat));
        TEST_ASSERT_EQUAL_MEMORY(&state, &repeat, sizeof(state));

        float distance = rdParticleEffectTest_Length(&state.pos);
        TEST_ASSERT_TRUE(distance > 0.0f);
        TEST_ASSERT_TRUE(fabsf(state.pos.z) <= 0.08f * distance + 1e-4f);
        TEST_ASSERT_TRUE(distance <= rdParticleEffect_GetReach(&style, 0.5f) + 1e-4f);

        size_t quadrant = (state.pos.x >= 0.0f ? 1u : 0u) | (state.pos.y >= 0.0f ? 2u : 0u);
        aQuadrants[quadrant] = true;
    }
    TEST_ASSERT_TRUE(aQuadrants[0]);
    TEST_ASSERT_TRUE(aQuadrants[1]);
    TEST_ASSERT_TRUE(aQuadrants[2]);
    TEST_ASSERT_TRUE(aQuadrants[3]);

    const float aAges[] = { 0.0f, 0.2f, 0.4f, 0.6f, 0.8f };
    float prevDistance = -1.0f;
    for ( size_t i = 0; i < STD_ARRAYLEN(aAges); ++i )
    {
        rdParticleState state;
        TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&style, 123u, 7u, 2.0f, aAges[i], 2.0f, &state));
        float distance = rdParticleEffectTest_Length(&state.pos);
        if ( i > 0u )
        {
            TEST_ASSERT_TRUE(distance > prevDistance);
        }
        TEST_ASSERT_TRUE(distance <= rdParticleEffect_GetReach(&style, aAges[i]) + 1e-4f);
        prevDistance = distance;
    }
}

TEST(rdParticleEffect, BurstAndDriftExactValuesBeforeRing)
{
    rdParticleStyle burstExact = rdParticleEffectTest_MakeExactStyle(RDPARTICLE_MOTION_BURST);
    rdParticleState state;
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&burstExact, 5u, 3u, 2.0f, 1.5f, 2.0f, &state));
    TEST_ASSERT_EQUAL_FLOAT(0x1.0fd1p+1f, state.pos.x);
    TEST_ASSERT_EQUAL_FLOAT(0x1.1d3a62p+2f, state.pos.y);
    TEST_ASSERT_EQUAL_FLOAT(-0x1.92e31p+2f, state.pos.z);
    TEST_ASSERT_EQUAL_FLOAT(2.0f, state.size);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, state.color.red);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, state.color.green);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, state.color.blue);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, state.color.alpha);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, state.angle);

    rdParticleStyle drift = rdParticleEffectTest_MakeStyle(RDPARTICLE_MOTION_DRIFT);
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&drift, 42u, 7u, 2.0f, 0.75f, 2.0f, &state));
    TEST_ASSERT_EQUAL_FLOAT(0x1.b049d2p+0f, state.pos.x);
    TEST_ASSERT_EQUAL_FLOAT(0x1.f3d7a4p-3f, state.pos.y);
    TEST_ASSERT_EQUAL_FLOAT(0x1.58b7cp-3f, state.pos.z);
    TEST_ASSERT_EQUAL_FLOAT(0x1.276eeep+1f, state.size);

    rdParticleStyle burst = rdParticleEffectTest_MakeStyle(RDPARTICLE_MOTION_BURST);
    TEST_ASSERT_TRUE(rdParticleEffect_Evaluate(&burst, 42u, 7u, 2.0f, 0.75f, 2.0f, &state));
    TEST_ASSERT_EQUAL_FLOAT(-0x1.81c23cp-2f, state.pos.x);
    TEST_ASSERT_EQUAL_FLOAT(0x1.64d47p+0f, state.pos.y);
    TEST_ASSERT_EQUAL_FLOAT(0x1.02aceep+1f, state.pos.z);
    TEST_ASSERT_EQUAL_FLOAT(0x1.276eeep+1f, state.size);
}

TEST_GROUP_RUNNER(rdParticleEffect)
{
    RUN_TEST_CASE(rdParticleEffect, DeterministicAndDistinctForSeedAndIndex);
    RUN_TEST_CASE(rdParticleEffect, BurstExactValuesWithAndWithoutDragAndGravity);
    RUN_TEST_CASE(rdParticleEffect, SizeAndColorCurvesAtBothEndsAndMidpoint);
    RUN_TEST_CASE(rdParticleEffect, ReachBoundsEveryParticleAndValuesAreValid);
    RUN_TEST_CASE(rdParticleEffect, DirectionMeanIsNearZeroOnEachAxis);
    RUN_TEST_CASE(rdParticleEffect, LifeLimitsAndBadInputsLeaveOutputUntouched);
    RUN_TEST_CASE(rdParticleEffect, CountRoundsAndClamps);
    RUN_TEST_CASE(rdParticleEffect, HashSeparatesNeighbouringSeedsAndIndices);
    RUN_TEST_CASE(rdParticleEffect, DriftStartsAtStartRadiusAndFallsByGravity);
    RUN_TEST_CASE(rdParticleEffect, DriftSwayStaysWithinLimitAndStartsMoving);
    RUN_TEST_CASE(rdParticleEffect, DriftFillsTheVolumeEvenly);
    RUN_TEST_CASE(rdParticleEffect, SpinTurnsOnlyWhenEnabledAndStaysLinear);
    RUN_TEST_CASE(rdParticleEffect, RingFliesOutwardFlatAcrossQuadrantsWithinReach);
    RUN_TEST_CASE(rdParticleEffect, BurstAndDriftExactValuesBeforeRing);
}

static void rdParticleEffectTest_RunAll(void)
{
    RUN_TEST_GROUP(rdParticleEffect);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, rdParticleEffectTest_RunAll);
}
