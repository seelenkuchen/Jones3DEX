// Added: the new inventory row's opening decision over every combination of its inputs, plus the
// Enhanced default and the QOL-off lock. The module is compiled directly.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesNewInventory.h>

#include <std/General/stdUtil.h>

TEST_GROUP(JonesNewInventory);

TEST_SETUP(JonesNewInventory)
{
    JonesNewInventory_SetEnabled(J3D_QOL_VALUE(true, false));
}

TEST_TEAR_DOWN(JonesNewInventory)
{
}

TEST(JonesNewInventory, DecisionUsesTheRowOnlyWhenEveryConditionAndTheOpenersStyleHold)
{
    static const JonesNewInventoryDevice aDevices[] = {
        JONESNEWINVENTORY_DEVICE_NONE,
        JONESNEWINVENTORY_DEVICE_KEYBOARD,
        JONESNEWINVENTORY_DEVICE_GAMEPAD,
    };

    int numCombinations = 0;
    for ( int mask = 0; mask < 64; ++mask )
    {
        const bool bEnabled    = (mask & 1) != 0;
        const bool bWheel      = (mask & 2) != 0;
        const bool bFixedTick  = (mask & 4) != 0;
        const bool bModernKey  = (mask & 8) != 0;
        const bool bModernPad  = (mask & 16) != 0;
        const bool bUnused     = (mask & 32) != 0;
        (void)bUnused;
        for ( size_t d = 0; d < STD_ARRAYLEN(aDevices); ++d )
        {
            const JonesNewInventoryDevice device = aDevices[d];
            const bool bExpected = bEnabled && bWheel && bFixedTick
                && ((device == JONESNEWINVENTORY_DEVICE_KEYBOARD && bModernKey)
                    || (device == JONESNEWINVENTORY_DEVICE_GAMEPAD && bModernPad));
            TEST_ASSERT_EQUAL_INT(bExpected,
                JonesNewInventory_ShouldUse(bEnabled, bWheel, bFixedTick, device,
                    bModernKey, bModernPad));
            ++numCombinations;
        }
    }
    TEST_ASSERT_EQUAL_INT(192, numCombinations);
}

TEST(JonesNewInventory, KeyboardAndGamepadStylesAreSeparate)
{
    TEST_ASSERT_TRUE(JonesNewInventory_ShouldUse(true, true, true,
        JONESNEWINVENTORY_DEVICE_KEYBOARD, true, false));
    TEST_ASSERT_FALSE(JonesNewInventory_ShouldUse(true, true, true,
        JONESNEWINVENTORY_DEVICE_KEYBOARD, false, true));
    TEST_ASSERT_TRUE(JonesNewInventory_ShouldUse(true, true, true,
        JONESNEWINVENTORY_DEVICE_GAMEPAD, false, true));
    TEST_ASSERT_FALSE(JonesNewInventory_ShouldUse(true, true, true,
        JONESNEWINVENTORY_DEVICE_GAMEPAD, true, false));
    TEST_ASSERT_FALSE(JonesNewInventory_ShouldUse(true, true, true,
        JONESNEWINVENTORY_DEVICE_NONE, true, true));
}

TEST(JonesNewInventory, EnhancedDefaultsOnAndQolOffStaysOff)
{
    JonesNewInventory_LoadConfig();
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(true, false), JonesNewInventory_IsEnabled());
    JonesNewInventory_SetEnabled(true);
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(true, false), JonesNewInventory_IsEnabled());
    JonesNewInventory_SetEnabled(false);
    TEST_ASSERT_FALSE(JonesNewInventory_IsEnabled());
}

TEST_GROUP_RUNNER(JonesNewInventory)
{
    RUN_TEST_CASE(JonesNewInventory, DecisionUsesTheRowOnlyWhenEveryConditionAndTheOpenersStyleHold);
    RUN_TEST_CASE(JonesNewInventory, KeyboardAndGamepadStylesAreSeparate);
    RUN_TEST_CASE(JonesNewInventory, EnhancedDefaultsOnAndQolOffStaysOff);
}

static void JonesNewInventoryTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesNewInventory);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesNewInventoryTest_RunAllTests);
}
