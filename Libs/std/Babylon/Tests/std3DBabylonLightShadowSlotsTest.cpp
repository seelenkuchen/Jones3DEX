// The light shadow slot selection tests (M11.4): candidate choice, the age rule, fading,
// hysteresis, stable slot indices and matching across a camera turn. They only call Reset/Update,
// so they need no device.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"

#include "../std3DBabylonLightShadowSlots.h"

#include <cstdint>
#include <cstring>

using namespace std3DLightShadowSlots;

TEST_GROUP(std3DLightShadowSlots);

TEST_SETUP(std3DLightShadowSlots)
{
}

TEST_TEAR_DOWN(std3DLightShadowSlots)
{
}

namespace
{
    const float kFocus[3] = { 0.0f, 0.0f, 0.0f };

    const float kIdentityViewToWorld[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };

    // A quarter turn about Z, so a world point at view (0, -1, 0) stays at world (1, 0, 0).
    const float kTurnedViewToWorld[16] = {
        0.0f, -1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };

    StdLight Light(float x, float y, float z, float minRadius, uint32_t flags = STD_LIGHT_ENABLED)
    {
        StdLight light = {};
        light.vx = x;
        light.vy = y;
        light.vz = z;
        light.minRadius = minRadius;
        light.flags = flags;
        return light;
    }

    void Step(State* pState, const StdLight* aLights, std::size_t numLights, float secStep)
    {
        Update(pState, aLights, numLights, kFocus, kIdentityViewToWorld, secStep);
    }

    int FindSlot(const State& state, int lightIndex)
    {
        for ( std::size_t slotIndex = 0; slotIndex < kNumSlots; ++slotIndex )
        {
            if ( state.slots[slotIndex].lightIndex == lightIndex )
            {
                return (int)slotIndex;
            }
        }
        return -1;
    }

    void AssertAllSlotsFree(const State& state)
    {
        for ( std::size_t slotIndex = 0; slotIndex < kNumSlots; ++slotIndex )
        {
            TEST_ASSERT_EQUAL_INT(-1, state.slots[slotIndex].lightIndex);
            TEST_ASSERT_EQUAL_FLOAT(0.0f, state.slots[slotIndex].strength);
        }
    }

    // Ages the given lights by five 0.05 s passes, enough for a tracked candidate to reach 0.2 s.
    void AgeLights(State* pState, const StdLight* aLights, std::size_t numLights)
    {
        for ( int i = 0; i < 5; ++i )
        {
            Step(pState, aLights, numLights, 0.05f);
        }
    }

    // Seeds a light as already old enough, so a single pass can show its fade without waiting.
    void SeedTrackedLight(State* pState, const StdLight& light)
    {
        Reset(pState);
        pState->tracked[0].worldPosition[0] = light.vx;
        pState->tracked[0].worldPosition[1] = light.vy;
        pState->tracked[0].worldPosition[2] = light.vz;
        pState->tracked[0].minRadius = light.minRadius;
        pState->tracked[0].secAge = kMinAgeSeconds;
        pState->numTracked = 1;
    }
}

TEST(std3DLightShadowSlots, ResetFreesEverySlotAndForgetsTracked)
{
    State state;
    std::memset(&state, 0xA5, sizeof(state));

    Reset(&state);

    TEST_ASSERT_EQUAL_size_t(0u, state.numTracked);
    AssertAllSlotsFree(state);
    for ( std::size_t slotIndex = 0; slotIndex < kNumSlots; ++slotIndex )
    {
        TEST_ASSERT_EQUAL_FLOAT(0.0f, state.slots[slotIndex].worldPosition[0]);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, state.slots[slotIndex].worldPosition[1]);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, state.slots[slotIndex].worldPosition[2]);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, state.slots[slotIndex].minRadius);
    }
}

TEST(std3DLightShadowSlots, ANewLightWaitsOutTheAgeRuleAndAMuzzleFlashNeverSlots)
{
    State state;
    Reset(&state);
    const StdLight aLights[1] = { Light(0.0f, 0.5f, 0.0f, 0.4f) };

    // Four passes reach 0.15 s of age; the new entry itself starts at 0.
    for ( int i = 0; i < 4; ++i )
    {
        Step(&state, aLights, 1u, 0.05f);
        TEST_ASSERT_EQUAL_INT(-1, FindSlot(state, 0));
    }

    // The fifth pass reaches 0.2 s of age, so the light may take a slot.
    Step(&state, aLights, 1u, 0.05f);
    TEST_ASSERT_TRUE(FindSlot(state, 0) >= 0);

    // A flash seen for 0.1 s and then gone never gets a slot.
    State flashState;
    Reset(&flashState);
    for ( int i = 0; i < 2; ++i )
    {
        Step(&flashState, aLights, 1u, 0.05f);
        TEST_ASSERT_EQUAL_INT(-1, FindSlot(flashState, 0));
    }
    Step(&flashState, NULL, 0u, 0.05f);
    AssertAllSlotsFree(flashState);
    TEST_ASSERT_EQUAL_size_t(0u, flashState.numTracked);

    // Seeing it again restarts its age, so one more pass does not slot it.
    Step(&flashState, aLights, 1u, 0.05f);
    TEST_ASSERT_EQUAL_INT(-1, FindSlot(flashState, 0));
}

TEST(std3DLightShadowSlots, FadeTakesFifteenHundredthsWhateverTheStepSplit)
{
    const StdLight aLights[1] = { Light(0.0f, 0.5f, 0.0f, 0.4f) };

    // One 0.15 s pass.
    State state;
    SeedTrackedLight(&state, aLights[0]);
    Step(&state, aLights, 1u, 0.15f);
    TEST_ASSERT_TRUE(FindSlot(state, 0) >= 0);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, state.slots[FindSlot(state, 0)].strength);

    // Three 0.05 s passes.
    Reset(&state);
    SeedTrackedLight(&state, aLights[0]);
    for ( int i = 0; i < 3; ++i )
    {
        Step(&state, aLights, 1u, 0.05f);
    }
    const int slotIndex = FindSlot(state, 0);
    TEST_ASSERT_TRUE(slotIndex >= 0);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, state.slots[slotIndex].strength);

    // Fifteen 0.01 s passes.
    Reset(&state);
    SeedTrackedLight(&state, aLights[0]);
    for ( int i = 0; i < 15; ++i )
    {
        Step(&state, aLights, 1u, 0.01f);
    }
    TEST_ASSERT_TRUE(FindSlot(state, 0) >= 0);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, state.slots[FindSlot(state, 0)].strength);

    // A zero step keeps a full strength and a young tracked entry as they are.
    Step(&state, aLights, 1u, 0.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, state.slots[FindSlot(state, 0)].strength);

    Reset(&state);
    SeedTrackedLight(&state, aLights[0]);
    state.tracked[0].secAge = 0.1f;
    Step(&state, aLights, 1u, 0.0f);
    TEST_ASSERT_EQUAL_size_t(1u, state.numTracked);
    TEST_ASSERT_EQUAL_FLOAT(0.1f, state.tracked[0].secAge);
    TEST_ASSERT_EQUAL_INT(-1, FindSlot(state, 0));
}

TEST(std3DLightShadowSlots, TheFourBestScoresTakeTheSlots)
{
    State state;
    Reset(&state);
    const float aRadii[6] = { 1.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f };
    StdLight aLights[6];
    for ( std::size_t i = 0; i < 6u; ++i )
    {
        aLights[i] = Light(0.0f, 0.0f, 0.0f, aRadii[i]);
    }

    AgeLights(&state, aLights, 6u);

    // Radii 32, 16, 8 and 4 are the top four, at light indices 5, 4, 3 and 2.
    TEST_ASSERT_EQUAL_INT(5, state.slots[0].lightIndex);
    TEST_ASSERT_EQUAL_INT(4, state.slots[1].lightIndex);
    TEST_ASSERT_EQUAL_INT(3, state.slots[2].lightIndex);
    TEST_ASSERT_EQUAL_INT(2, state.slots[3].lightIndex);
}

TEST(std3DLightShadowSlots, HysteresisKeepsASlottedLightAgainstASlightlyBetterOne)
{
    State state;
    Reset(&state);
    StdLight aLights[5] = {
        Light(0.0f, 0.5f, 0.0f, 12.0f),
        Light(0.0f, 0.5f, 0.0f, 6.0f),
        Light(0.0f, 0.5f, 0.0f, 3.0f),
        Light(0.0f, 1.0f, 0.0f, 1.0f), // A
        Light(0.0f, 0.9f, 0.0f, 1.0f), // B, the same radius, score 1.1 of A's
    };

    // A and the three strong lights fill all four slots.
    AgeLights(&state, aLights, 4u);
    const int slotA = FindSlot(state, 3);
    TEST_ASSERT_TRUE(slotA >= 0);

    // B ages in; once eligible it scores 1.1 times A, but A keeps its slot.
    AgeLights(&state, aLights, 5u);
    TEST_ASSERT_TRUE(FindSlot(state, 3) >= 0);
    TEST_ASSERT_EQUAL_INT(-1, FindSlot(state, 4));
}

TEST(std3DLightShadowSlots, AChallengerPastTheKeepRatioTakesTheSlotOnceItFrees)
{
    State state;
    Reset(&state);
    StdLight aLights[5] = {
        Light(0.0f, 0.5f, 0.0f, 12.0f),
        Light(0.0f, 0.5f, 0.0f, 6.0f),
        Light(0.0f, 0.5f, 0.0f, 3.0f),
        Light(0.0f, 1.0f, 0.0f, 1.0f),      // A
        Light(0.0f, 0.6857f, 0.0f, 1.0f),   // B, the same radius, score about 1.4 of A's
    };

    AgeLights(&state, aLights, 4u);
    TEST_ASSERT_TRUE(FindSlot(state, 3) >= 0);

    // B becomes eligible, A drops below kKeepRatio of B and fades out; B then takes the slot.
    for ( int i = 0; i < 9; ++i )
    {
        Step(&state, aLights, 5u, 0.05f);
    }
    TEST_ASSERT_EQUAL_INT(-1, FindSlot(state, 3));
    TEST_ASSERT_TRUE(FindSlot(state, 4) >= 0);
}

TEST(std3DLightShadowSlots, ASlottedLightKeepsItsSlotIndexWhileOthersComeAndGo)
{
    State state;
    Reset(&state);
    StdLight aAged[3] = {
        Light(0.0f, 1.0f, 0.0f, 3.0f),
        Light(0.0f, 1.0f, 0.0f, 2.0f),
        Light(0.0f, 1.0f, 0.0f, 1.0f),
    };

    AgeLights(&state, aAged, 3u);
    TEST_ASSERT_EQUAL_INT(0, FindSlot(state, 0));
    TEST_ASSERT_EQUAL_INT(1, FindSlot(state, 1));

    // The slot-0 light and the third light vanish; the kept light stays in slot 1, now at list index 0.
    const StdLight aKept[1] = { aAged[1] };
    Step(&state, aKept, 1u, 0.05f);
    TEST_ASSERT_EQUAL_INT(-1, state.slots[0].lightIndex);
    TEST_ASSERT_EQUAL_INT(0, state.slots[1].lightIndex);

    // A new light ages in and takes the free slot 0, while the kept light stays in slot 1.
    StdLight aPair[2] = { aAged[1], Light(0.0f, 1.0f, 0.0f, 1.3f) };
    for ( int i = 0; i < 5; ++i )
    {
        Step(&state, aPair, 2u, 0.05f);
        TEST_ASSERT_EQUAL_INT(0, state.slots[1].lightIndex);
    }
    TEST_ASSERT_EQUAL_INT(1, state.slots[0].lightIndex);
    TEST_ASSERT_EQUAL_INT(0, state.slots[1].lightIndex);
}

TEST(std3DLightShadowSlots, MatchingSurvivesACameraTurn)
{
    State state;
    Reset(&state);
    const StdLight aLights[1] = { Light(1.0f, 0.0f, 0.0f, 1.0f) };

    AgeLights(&state, aLights, 1u);
    const int slotIndex = FindSlot(state, 0);
    TEST_ASSERT_TRUE(slotIndex >= 0);
    const float strengthBefore = state.slots[slotIndex].strength;

    // The same world light: the camera turned a quarter turn and its view position counter-rotated.
    const StdLight aTurned[1] = { Light(0.0f, -1.0f, 0.0f, 1.0f) };
    Update(&state, aTurned, 1u, kFocus, kTurnedViewToWorld, 0.05f);

    TEST_ASSERT_EQUAL_INT(slotIndex, FindSlot(state, 0));
    TEST_ASSERT_TRUE(state.slots[slotIndex].strength > strengthBefore);
}

TEST(std3DLightShadowSlots, ADisabledLightFreesItsSlotAtOnce)
{
    State state;
    Reset(&state);
    StdLight aLights[1] = { Light(0.0f, 0.5f, 0.0f, 0.4f) };

    AgeLights(&state, aLights, 1u);
    TEST_ASSERT_TRUE(FindSlot(state, 0) >= 0);

    aLights[0].flags = 0u;
    Step(&state, aLights, 1u, 0.05f);

    AssertAllSlotsFree(state);
}

TEST(std3DLightShadowSlots, AnEmptyListFreesEverySlot)
{
    State state;
    Reset(&state);
    const StdLight aLights[2] = {
        Light(0.0f, 0.5f, 0.0f, 0.4f),
        Light(0.0f, 0.6f, 0.0f, 0.5f),
    };

    AgeLights(&state, aLights, 2u);
    TEST_ASSERT_TRUE(FindSlot(state, 0) >= 0);

    Update(&state, NULL, 0u, kFocus, kIdentityViewToWorld, 0.05f);

    AssertAllSlotsFree(state);
    TEST_ASSERT_EQUAL_size_t(0u, state.numTracked);
}

TEST(std3DLightShadowSlots, TheSameSequenceGivesIdenticalStates)
{
    State aState;
    State bState;
    Reset(&aState);
    Reset(&bState);

    StdLight aLights[5] = {
        Light(0.0f, 0.5f, 0.0f, 4.0f),
        Light(0.1f, 0.7f, 0.2f, 2.0f),
        Light(-0.2f, 0.9f, 0.1f, 1.0f),
        Light(0.0f, 1.1f, 0.0f, 1.5f),
        Light(0.3f, 0.4f, -0.1f, 3.0f),
    };

    for ( int i = 0; i < 12; ++i )
    {
        const float* pViewToWorld = (i % 3 == 0) ? kTurnedViewToWorld : kIdentityViewToWorld;
        const float secStep = (i % 4 == 0) ? 0.0f : ((i % 5 == 0) ? -0.02f : 0.05f);
        Update(&aState, aLights, 5u, kFocus, pViewToWorld, secStep);
        Update(&bState, aLights, 5u, kFocus, pViewToWorld, secStep);

        // Drop a light in the middle so both states see it vanish.
        if ( i == 5 )
        {
            aLights[2] = aLights[4];
        }
    }

    TEST_ASSERT_EQUAL_INT(0, std::memcmp(&aState, &bState, sizeof(State)));
}

TEST_GROUP_RUNNER(std3DLightShadowSlots)
{
    RUN_TEST_CASE(std3DLightShadowSlots, ResetFreesEverySlotAndForgetsTracked);
    RUN_TEST_CASE(std3DLightShadowSlots, ANewLightWaitsOutTheAgeRuleAndAMuzzleFlashNeverSlots);
    RUN_TEST_CASE(std3DLightShadowSlots, FadeTakesFifteenHundredthsWhateverTheStepSplit);
    RUN_TEST_CASE(std3DLightShadowSlots, TheFourBestScoresTakeTheSlots);
    RUN_TEST_CASE(std3DLightShadowSlots, HysteresisKeepsASlottedLightAgainstASlightlyBetterOne);
    RUN_TEST_CASE(std3DLightShadowSlots, AChallengerPastTheKeepRatioTakesTheSlotOnceItFrees);
    RUN_TEST_CASE(std3DLightShadowSlots, ASlottedLightKeepsItsSlotIndexWhileOthersComeAndGo);
    RUN_TEST_CASE(std3DLightShadowSlots, MatchingSurvivesACameraTurn);
    RUN_TEST_CASE(std3DLightShadowSlots, ADisabledLightFreesItsSlotAtOnce);
    RUN_TEST_CASE(std3DLightShadowSlots, AnEmptyListFreesEverySlot);
    RUN_TEST_CASE(std3DLightShadowSlots, TheSameSequenceGivesIdenticalStates);
}
