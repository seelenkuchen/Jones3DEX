// The torch shadow emitter helper tests (M11.4b): the synthetic StdLights that the emitter list adds
// to the point-shadow slot selection, without a device.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"

#include "../stdRenderBabylonTorchShadows.h"

#include <std/General/std3D.h>

#include <array>

using namespace std3DBabylonTest;
using namespace stdRenderBabylonInternal;

TEST_GROUP(stdRenderBabylonTorchShadows);

TEST_SETUP(stdRenderBabylonTorchShadows)
{
}

TEST_TEAR_DOWN(stdRenderBabylonTorchShadows)
{
}

namespace
{
    const float kIdentity[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };

    const float kTranslation[16] = {
        1.0f, 0.0f, 0.0f, 10.0f,
        0.0f, 1.0f, 0.0f, 20.0f,
        0.0f, 0.0f, 1.0f, 30.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };

    const StdShadowEmitter kEmitter = { 1.0f, 2.0f, 3.0f, 4.0f, 0.5f };
}

TEST(stdRenderBabylonTorchShadows, AnIdentityMatrixKeepsThePosition)
{
    StdLight light{};
    TEST_ASSERT_EQUAL_size_t(1u, stdRenderBabylon_AppendEmitterLights(&kEmitter, 1u, kIdentity,
        &light, 0u, 1u));

    TEST_ASSERT_EQUAL_FLOAT(1.0f, light.vx);
    TEST_ASSERT_EQUAL_FLOAT(2.0f, light.vy);
    TEST_ASSERT_EQUAL_FLOAT(3.0f, light.vz);
    TEST_ASSERT_EQUAL_FLOAT(4.0f, light.minRadius);
    TEST_ASSERT_EQUAL_FLOAT(4.0f, light.maxRadius);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, light.red);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, light.green);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, light.blue);
    TEST_ASSERT_EQUAL_UINT32(STD_LIGHT_ENABLED, light.flags);
}

TEST(stdRenderBabylonTorchShadows, ATranslationIsApplied)
{
    StdLight light{};
    TEST_ASSERT_EQUAL_size_t(1u, stdRenderBabylon_AppendEmitterLights(&kEmitter, 1u, kTranslation,
        &light, 0u, 1u));

    TEST_ASSERT_EQUAL_FLOAT(11.0f, light.vx);
    TEST_ASSERT_EQUAL_FLOAT(22.0f, light.vy);
    TEST_ASSERT_EQUAL_FLOAT(33.0f, light.vz);
}

TEST(stdRenderBabylonTorchShadows, StartsAtNumInAndRespectsCapacity)
{
    const StdShadowEmitter aEmitters[3] = {
        { 1.0f, 0.0f, 0.0f, 1.0f, 0.1f },
        { 2.0f, 0.0f, 0.0f, 1.0f, 0.2f },
        { 3.0f, 0.0f, 0.0f, 1.0f, 0.3f },
    };
    std::array<StdLight, 3> aLights{};

    // One slot is already taken, so only two emitters fit; the third is dropped.
    TEST_ASSERT_EQUAL_size_t(3u, stdRenderBabylon_AppendEmitterLights(aEmitters, 3u, kIdentity,
        aLights.data(), 1u, aLights.size()));
    TEST_ASSERT_EQUAL_FLOAT(1.0f, aLights[1].vx);
    TEST_ASSERT_EQUAL_FLOAT(0.1f, aLights[1].red);
    TEST_ASSERT_EQUAL_FLOAT(2.0f, aLights[2].vx);
    TEST_ASSERT_EQUAL_FLOAT(0.2f, aLights[2].red);

    // A full array takes nothing and returns the count it was given.
    TEST_ASSERT_EQUAL_size_t(3u, stdRenderBabylon_AppendEmitterLights(aEmitters, 3u, kIdentity,
        aLights.data(), 3u, aLights.size()));
}

TEST(stdRenderBabylonTorchShadows, NullInputsChangeNothing)
{
    StdLight light{};
    TEST_ASSERT_EQUAL_size_t(2u, stdRenderBabylon_AppendEmitterLights(nullptr, 1u, kIdentity,
        &light, 2u, 1u));
    TEST_ASSERT_EQUAL_size_t(2u, stdRenderBabylon_AppendEmitterLights(&kEmitter, 1u, nullptr,
        &light, 2u, 1u));
    TEST_ASSERT_EQUAL_size_t(2u, stdRenderBabylon_AppendEmitterLights(&kEmitter, 1u, kIdentity,
        nullptr, 2u, 1u));
}

TEST_GROUP_RUNNER(stdRenderBabylonTorchShadows)
{
    RUN_TEST_CASE(stdRenderBabylonTorchShadows, AnIdentityMatrixKeepsThePosition);
    RUN_TEST_CASE(stdRenderBabylonTorchShadows, ATranslationIsApplied);
    RUN_TEST_CASE(stdRenderBabylonTorchShadows, StartsAtNumInAndRespectsCapacity);
    RUN_TEST_CASE(stdRenderBabylonTorchShadows, NullInputsChangeNothing);
}
