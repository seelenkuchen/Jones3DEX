#include <unity_fixture.h>

#include <string.h>

#include <rdroid/Primitives/rdParticleEffect.h>
#include <std/General/stdUtil.h>
#include <sith/Engine/sithParticleStyle.h>

TEST_GROUP(sithParticleStyle);

TEST_SETUP(sithParticleStyle)
{
}

TEST_TEAR_DOWN(sithParticleStyle)
{
}

static void sithParticleStyleTest_AssertSnowStyle(const rdParticleStyle* pStyle, float maxRadius)
{
    TEST_ASSERT_EQUAL_INT(RDPARTICLE_MOTION_DRIFT, pStyle->motion);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 4.0f, pStyle->countScale);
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
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.6f, pStyle->minSize);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.6f, pStyle->maxSize);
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

    const char* aNames[] = {
        "snow", "SNOW", "Snow", "skitoSnow", "SKITOSNOW", "SkitoSnow", "timSnow", "TIMSNOW", "TimSnow"
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aNames); ++i )
    {
        rdParticleStyle style;
        memset(&style, 0xA5, sizeof(style));
        TEST_ASSERT_TRUE(sithParticleStyle_Build(aNames[i], &info, &style));
        sithParticleStyleTest_AssertSnowStyle(&style, 12.5f);
    }
}

TEST(sithParticleStyle, ScalesBothRadiiByTheCloudMaxRadius)
{
    SithParticleInfo info = { 0 };
    info.maxRadius = 3.25f;
    rdParticleStyle style;
    TEST_ASSERT_TRUE(sithParticleStyle_Build("snow", &info, &style));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.minRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 3.25f, style.maxRadius);

    info.maxRadius = 0.0f;
    TEST_ASSERT_TRUE(sithParticleStyle_Build("snow", &info, &style));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.minRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.maxRadius);
}

TEST(sithParticleStyle, RejectsUnknownNamesAndNullArguments)
{
    SithParticleInfo info = { 0 };
    info.maxRadius = 2.0f;

    rdParticleStyle sentinel;
    memset(&sentinel, 0xA5, sizeof(sentinel));
    rdParticleStyle style = sentinel;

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

TEST_GROUP_RUNNER(sithParticleStyle)
{
    RUN_TEST_CASE(sithParticleStyle, BuildsTheThreeSnowNamesInAnyCase);
    RUN_TEST_CASE(sithParticleStyle, ScalesBothRadiiByTheCloudMaxRadius);
    RUN_TEST_CASE(sithParticleStyle, RejectsUnknownNamesAndNullArguments);
}
