#include <unity_fixture.h>

#include <string.h>

#include <sith/Engine/sithParticle.h>

TEST_GROUP(sithParticle);

TEST_SETUP(sithParticle)
{
}

TEST_TEAR_DOWN(sithParticle)
{
}

TEST(sithParticle, EffectAgeClampsWhenBirthIsLaterThanGameTime)
{
    rdParticle particle;
    memset(&particle, 0, sizeof(particle));
    particle.msecBorn = 5000u;

    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, sithParticle_GetEffectAge(&particle, 4000u));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, sithParticle_GetEffectAge(&particle, 5000u));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, sithParticle_GetEffectAge(&particle, 6000u));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, sithParticle_GetEffectAge(NULL, 6000u));
}

TEST_GROUP_RUNNER(sithParticle)
{
    RUN_TEST_CASE(sithParticle, EffectAgeClampsWhenBirthIsLaterThanGameTime);
}
