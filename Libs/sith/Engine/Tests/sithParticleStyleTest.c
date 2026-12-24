#include <unity_fixture.h>

#include <ctype.h>
#include <math.h>
#include <string.h>

#include <rdroid/Primitives/rdParticleEffect.h>
#include <std/General/stdUtil.h>
#include <sith/Engine/sithParticleStyle.h>

size_t sithParticleStyle_GetEntryCountForTest(void);
const char* sithParticleStyle_GetEntryNameForTest(size_t index);

TEST_GROUP(sithParticleStyle);

TEST_SETUP(sithParticleStyle)
{
}

TEST_TEAR_DOWN(sithParticleStyle)
{
}

static const char* const sithParticleStyleTest_aNames[] = {
    "snow", "skitoSnow", "timSnow",
    "redSparks", "+imp4_sparks1", "minecarSparks", "lavaSparks", "lavaDeathSparks", "bugSparks",
    "blueSparks", "+imp4_sparks2",
    "flameSparks1", "lavaPlume",
    "h2oFX", "h2oFlueFX", "h2oMiniFX", "titanicH2oFX", "paddleSplash", "+spray", "spritleMist",
    "bullBubbles", "whirlpoolA", "whirlpoolB",
    "explosionDust", "chopperDustFX", "+iceChickenExplA", "+iceChickenExplB", "+iceChickenExplC",
    "+iceChickenExplD",
    "stained_class", "slashLeaves", "vineDebris",
    "+imp2_dust", "+imp2_trail", "imp_idlemagic", "shs_flowerdust",
    "eyeCandy", "lbossSparksLg", "lbossSparksMd", "quetzSparksLg", "rbossSparks",
    "ibossClawhit", "ibossDeath", "ibossDebris", "ibossImpact", "ibossSparks",
    "mardukCharge", "mardukHitSparks", "mardukHitTrail", "mardukTrail",
    "mophiaHurtExp", "mophiaHurting", "mophiaSparks", "mophiaSparksLg", "mophiaSparksSm",
    "lbossFntn", "quetzFntn", "rbossFntnLg", "rbossFntnMd",
};

static void sithParticleStyleTest_AssertSnowStyle(const rdParticleStyle* pStyle, float maxRadius, float nearBox)
{
    TEST_ASSERT_EQUAL_INT(RDPARTICLE_MOTION_DRIFT, pStyle->motion);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 16.0f, pStyle->countScale);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pStyle->minRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, maxRadius, pStyle->maxRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pStyle->minSpeed);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pStyle->maxSpeed);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pStyle->drag);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pStyle->gravity);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.03f, pStyle->swayRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.2f, pStyle->swayRate);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.7f, pStyle->minLife);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, pStyle->maxLife);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.2f, pStyle->minSize);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 3.0f, pStyle->maxSize);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pStyle->maxSpin);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, nearBox, pStyle->nearBox);
    for ( size_t i = 0; i < 4u; ++i )
    {
        TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, pStyle->aSizeCurve[i]);
        TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, pStyle->aColorCurve[i].red);
        TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, pStyle->aColorCurve[i].green);
        TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, pStyle->aColorCurve[i].blue);
    }
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pStyle->aColorCurve[0].alpha);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, pStyle->aColorCurve[1].alpha);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, pStyle->aColorCurve[2].alpha);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pStyle->aColorCurve[3].alpha);
}

TEST(sithParticleStyle, BuildsTheThreeSnowNamesInAnyCase)
{
    SithParticleInfo info = { 0 };
    info.maxRadius = 12.5f;
    info.growthSpeed = 1.0f;

    const char* aNames[] = {
        "snow", "SNOW", "Snow", "skitoSnow", "SKITOSNOW", "SkitoSnow", "timSnow", "TIMSNOW", "TimSnow"
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aNames); ++i )
    {
        rdParticleStyle style;
        memset(&style, 0xA5, sizeof(style));
        TEST_ASSERT_TRUE(sithParticleStyle_Build(aNames[i], &info, &style));
        sithParticleStyleTest_AssertSnowStyle(&style, 12.5f, 2.0f);
    }
}

TEST(sithParticleStyle, EveryNameResolvesAndTheTableHasNoDuplicates)
{
    const size_t numTable = sithParticleStyle_GetEntryCountForTest();
    TEST_ASSERT_EQUAL_size_t(STD_ARRAYLEN(sithParticleStyleTest_aNames), numTable);

    for ( size_t i = 0; i < numTable; ++i )
    {
        const char* pTableName = sithParticleStyle_GetEntryNameForTest(i);
        TEST_ASSERT_NOT_NULL(pTableName);
        for ( size_t j = 0; j < i; ++j )
        {
            const char* pOtherName = sithParticleStyle_GetEntryNameForTest(j);
            TEST_ASSERT_TRUE_MESSAGE(strcmpi(pTableName, pOtherName) != 0, pTableName);
        }

        size_t matches = 0;
        for ( size_t k = 0; k < STD_ARRAYLEN(sithParticleStyleTest_aNames); ++k )
        {
            if ( strcmpi(pTableName, sithParticleStyleTest_aNames[k]) == 0 )
            {
                ++matches;
            }
        }
        TEST_ASSERT_EQUAL_size_t(1u, matches);
    }

    SithParticleInfo info = { 0 };
    info.maxRadius = 2.0f;
    info.growthSpeed = 1.0f;
    for ( size_t i = 0; i < STD_ARRAYLEN(sithParticleStyleTest_aNames); ++i )
    {
        const char* pName = sithParticleStyleTest_aNames[i];
        char aUpper[64];
        char aLower[64];
        const size_t len = strlen(pName);
        TEST_ASSERT_TRUE(len < sizeof(aUpper));
        for ( size_t c = 0; c < len; ++c )
        {
            aUpper[c] = (char)toupper((unsigned char)pName[c]);
            aLower[c] = (char)tolower((unsigned char)pName[c]);
        }
        aUpper[len] = '\0';
        aLower[len] = '\0';

        rdParticleStyle style;
        TEST_ASSERT_TRUE(sithParticleStyle_Build(pName, &info, &style));
        TEST_ASSERT_TRUE(sithParticleStyle_Build(aUpper, &info, &style));
        TEST_ASSERT_TRUE(sithParticleStyle_Build(aLower, &info, &style));
    }
}

TEST(sithParticleStyle, NearBoxIsEnabledOnlyForSnowWithLargeRadius)
{
    SithParticleInfo info = { 0 };
    info.growthSpeed = 1.0f;
    rdParticleStyle style;

    info.maxRadius = 2.0f;
    TEST_ASSERT_TRUE(sithParticleStyle_Build("skitoSnow", &info, &style));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 2.0f, style.nearBox);

    info.maxRadius = nextafterf(1.0f, 2.0f);
    TEST_ASSERT_TRUE(sithParticleStyle_Build("timSnow", &info, &style));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 2.0f, style.nearBox);

    info.maxRadius = 1.0f;
    TEST_ASSERT_TRUE(sithParticleStyle_Build("skitoSnow", &info, &style));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.nearBox);

    info.maxRadius = 0.75f;
    TEST_ASSERT_TRUE(sithParticleStyle_Build("snow", &info, &style));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.nearBox);

    info.maxRadius = 5.0f;
    TEST_ASSERT_TRUE(sithParticleStyle_Build("redSparks", &info, &style));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.nearBox);

    for ( size_t i = 0; i < STD_ARRAYLEN(sithParticleStyleTest_aNames); ++i )
    {
        const char* pName = sithParticleStyleTest_aNames[i];
        info.maxRadius = 2.0f;
        TEST_ASSERT_TRUE(sithParticleStyle_Build(pName, &info, &style));
        const bool bSnow = strcmpi(pName, "snow") == 0
            || strcmpi(pName, "skitoSnow") == 0
            || strcmpi(pName, "timSnow") == 0;
        TEST_ASSERT_FLOAT_WITHIN(1e-6f, bSnow ? 2.0f : 0.0f, style.nearBox);
    }
}

TEST(sithParticleStyle, ScalesSpeedsByMaxRadiusTimesGrowthSpeed)
{
    SithParticleInfo info = { 0 };
    info.maxRadius = 0.02f;
    info.growthSpeed = 50.0f;
    rdParticleStyle style;

    TEST_ASSERT_TRUE(sithParticleStyle_Build("redSparks", &info, &style));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.minRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.02f, style.maxRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.25f, style.minSpeed);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.2f, style.maxSpeed);

    info.growthSpeed = 0.0f;
    TEST_ASSERT_TRUE(sithParticleStyle_Build("redSparks", &info, &style));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.minRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.02f, style.maxRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.minSpeed);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.maxSpeed);
}

TEST(sithParticleStyle, RejectsNamesWithoutAStyleAndUnknownNames)
{
    SithParticleInfo info = { 0 };
    info.maxRadius = 2.0f;
    info.growthSpeed = 1.0f;

    rdParticleStyle sentinel;
    memset(&sentinel, 0xA5, sizeof(sentinel));
    rdParticleStyle style = sentinel;

    const char* aUnstyled[] = { "energyWhirlpool", "skitoDevil", "lilskitoDevil", "_particle" };
    for ( size_t i = 0; i < STD_ARRAYLEN(aUnstyled); ++i )
    {
        TEST_ASSERT_FALSE(sithParticleStyle_Build(aUnstyled[i], &info, &style));
        TEST_ASSERT_EQUAL_MEMORY(&sentinel, &style, sizeof(style));
    }

    TEST_ASSERT_FALSE(sithParticleStyle_Build("snowman", &info, &style));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &style, sizeof(style));
    TEST_ASSERT_FALSE(sithParticleStyle_Build("", &info, &style));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &style, sizeof(style));
    TEST_ASSERT_FALSE(sithParticleStyle_Build(NULL, &info, &style));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &style, sizeof(style));
    TEST_ASSERT_FALSE(sithParticleStyle_Build("snow", NULL, &style));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &style, sizeof(style));
    TEST_ASSERT_FALSE(sithParticleStyle_Build("snow", &info, NULL));
}

TEST(sithParticleStyle, EveryRowEvaluatesFiniteWithinColourAndLifeLimits)
{
    SithParticleInfo info = { 0 };
    info.maxRadius = 1.0f;
    info.growthSpeed = 1.0f;

    for ( size_t nameNum = 0; nameNum < STD_ARRAYLEN(sithParticleStyleTest_aNames); ++nameNum )
    {
        const char* pName = sithParticleStyleTest_aNames[nameNum];
        rdParticleStyle style;
        TEST_ASSERT_TRUE(sithParticleStyle_Build(pName, &info, &style));

        TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.nearBox);
        TEST_ASSERT_TRUE(style.minLife >= 0.0f && style.minLife <= 1.0f);
        TEST_ASSERT_TRUE(style.maxLife >= 0.0f && style.maxLife <= 1.0f);
        TEST_ASSERT_TRUE(style.minLife <= style.maxLife);

        const float secLife = 1.0f;
        const size_t count = rdParticleEffect_GetCount(&style, 4u);
        for ( size_t step = 0; step <= 20u; ++step )
        {
            const float secAge = secLife * (float)step / 20.0f;
            for ( size_t index = 0; index < count; ++index )
            {
                rdParticleState state;
                if ( !rdParticleEffect_Evaluate(&style, 4321u, index, 1.0f, secAge, secLife, &state) )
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
            }
        }
    }
}

TEST_GROUP_RUNNER(sithParticleStyle)
{
    RUN_TEST_CASE(sithParticleStyle, BuildsTheThreeSnowNamesInAnyCase);
    RUN_TEST_CASE(sithParticleStyle, EveryNameResolvesAndTheTableHasNoDuplicates);
    RUN_TEST_CASE(sithParticleStyle, NearBoxIsEnabledOnlyForSnowWithLargeRadius);
    RUN_TEST_CASE(sithParticleStyle, ScalesSpeedsByMaxRadiusTimesGrowthSpeed);
    RUN_TEST_CASE(sithParticleStyle, RejectsNamesWithoutAStyleAndUnknownNames);
    RUN_TEST_CASE(sithParticleStyle, EveryRowEvaluatesFiniteWithinColourAndLifeLimits);
}
