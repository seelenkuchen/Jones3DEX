// Added: the weapon wheel's healing item choice: valid ids, restore, reset and Set, the active
// flag, the one-shot use request and its clearing, and new-game inventory reset.
#include <unity_fixture.h>

#include <string.h>

#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithInventory.h>

TEST_GROUP(sithHealthChoice);

static const int sithHealthChoiceTest_aOrder[SITHHEALTHCHOICE_NUMITEMS] = { 39, 49, 38, 48, 46 };

TEST_SETUP(sithHealthChoice)
{
    sithHealthChoice_Reset();
    sithHealthChoice_SetActive(false);
}

TEST_TEAR_DOWN(sithHealthChoice)
{
    sithHealthChoice_Reset();
    sithHealthChoice_SetActive(false);
}

TEST(sithHealthChoice, ValidIdsRestoreAndReset)
{
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    for ( int i = 0; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
    {
        TEST_ASSERT_EQUAL_INT(sithHealthChoiceTest_aOrder[i], sithHealthChoice_aItems[i]);
        TEST_ASSERT_TRUE(sithHealthChoice_IsValidItem(sithHealthChoiceTest_aOrder[i]));
    }

    TEST_ASSERT_EQUAL_INT(5, SITHHEALTHCHOICE_NUMITEMS);
    TEST_ASSERT_EQUAL_INT(4, SITHHEALTHCHOICE_NUMAUTOITEMS);
    TEST_ASSERT_EQUAL_INT(46, SITHHEALTHCHOICE_POISONKIT);

    TEST_ASSERT_FALSE(sithHealthChoice_IsValidItem(0));
    TEST_ASSERT_FALSE(sithHealthChoice_IsValidItem(1));
    TEST_ASSERT_FALSE(sithHealthChoice_IsValidItem(40));
    TEST_ASSERT_FALSE(sithHealthChoice_IsValidItem(45));
    TEST_ASSERT_FALSE(sithHealthChoice_IsValidItem(47));
    TEST_ASSERT_FALSE(sithHealthChoice_IsValidItem(39 + 100));
    TEST_ASSERT_FALSE(sithHealthChoice_IsValidItem(-39));

    sithHealthChoice_Restore(48);
    TEST_ASSERT_EQUAL_INT(48, sithHealthChoice_Get());
    sithHealthChoice_Restore(49);
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
    sithHealthChoice_Restore(200);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    sithHealthChoice_Restore(38);
    sithHealthChoice_Restore(46);
    TEST_ASSERT_EQUAL_INT(46, sithHealthChoice_Get());
    sithHealthChoice_Restore(0);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    sithHealthChoice_Restore(3908);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());

    sithHealthChoice_Restore(39);
    sithHealthChoice_Reset();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
}

TEST(sithHealthChoice, ActiveFlagIsSeparateFromChoiceAndReset)
{
    TEST_ASSERT_FALSE(sithHealthChoice_IsActive());
    sithHealthChoice_SetActive(true);
    TEST_ASSERT_TRUE(sithHealthChoice_IsActive());
    sithHealthChoice_SetActive(false);
    TEST_ASSERT_FALSE(sithHealthChoice_IsActive());

    sithHealthChoice_Restore(39);
    sithHealthChoice_SetActive(true);
    sithHealthChoice_Reset();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    TEST_ASSERT_TRUE(sithHealthChoice_IsActive());

    sithHealthChoice_SetActive(false);
    sithHealthChoice_Restore(38);
    TEST_ASSERT_EQUAL_INT(38, sithHealthChoice_Get());
    TEST_ASSERT_FALSE(sithHealthChoice_IsActive());
}

TEST(sithHealthChoice, SetValidatesAndStores)
{
    sithHealthChoice_Set(39);
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
    sithHealthChoice_Set(49);
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
    sithHealthChoice_Set(38);
    TEST_ASSERT_EQUAL_INT(38, sithHealthChoice_Get());
    sithHealthChoice_Set(48);
    TEST_ASSERT_EQUAL_INT(48, sithHealthChoice_Get());
    sithHealthChoice_Set(SITHHEALTHCHOICE_POISONKIT);
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT, sithHealthChoice_Get());

    sithHealthChoice_Set(0);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    sithHealthChoice_Set(39);
    sithHealthChoice_Set(200);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    sithHealthChoice_Set(48);
    sithHealthChoice_Set(-39);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
}

TEST(sithHealthChoice, RequestUseIsOneShotAndIgnoredWhileInactiveOrInvalid)
{
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    // Inactive: ignored.
    sithHealthChoice_RequestUse(49);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    sithHealthChoice_SetActive(true);
    sithHealthChoice_RequestUse(49);
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_TakeUseRequest());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    // Invalid ids are ignored.
    sithHealthChoice_RequestUse(0);
    sithHealthChoice_RequestUse(40);
    sithHealthChoice_RequestUse(-1);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    // Reset clears the request and leaves active alone.
    sithHealthChoice_RequestUse(38);
    sithHealthChoice_Reset();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
    TEST_ASSERT_TRUE(sithHealthChoice_IsActive());

    // Restore clears the request.
    sithHealthChoice_RequestUse(48);
    sithHealthChoice_Restore(46);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
    TEST_ASSERT_EQUAL_INT(46, sithHealthChoice_Get());

    // SetActive(false) clears the request.
    sithHealthChoice_RequestUse(SITHHEALTHCHOICE_POISONKIT);
    sithHealthChoice_SetActive(false);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
    sithHealthChoice_RequestUse(39);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
}

TEST(sithHealthChoice, NewGameInventoryResetClearsChoiceButLevelChangeKeepsIt)
{
    SithThing thing;
    SithPlayer player;
    memset(&thing, 0, sizeof(thing));
    memset(&player, 0, sizeof(player));
    thing.type = SITH_THING_PLAYER;
    thing.thingInfo.actorInfo.pPlayer = &player;

    sithInventory_ResetGlobals();
    TEST_ASSERT_EQUAL_INT(1, sithInventory_g_bInitInventory);
    sithHealthChoice_Restore(48);
    sithHealthChoice_SetActive(true);

    // A new game's inventory initialisation resets the choice once and leaves active alone.
    sithInventory_ResetInventory(&thing);
    TEST_ASSERT_EQUAL_INT(0, sithInventory_g_bInitInventory);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    TEST_ASSERT_TRUE(sithHealthChoice_IsActive());

    // A normal level change keeps it.
    sithHealthChoice_Restore(38);
    sithInventory_ResetInventory(&thing);
    TEST_ASSERT_EQUAL_INT(38, sithHealthChoice_Get());
    TEST_ASSERT_TRUE(sithHealthChoice_IsActive());
}

TEST_GROUP_RUNNER(sithHealthChoice)
{
    RUN_TEST_CASE(sithHealthChoice, ValidIdsRestoreAndReset);
    RUN_TEST_CASE(sithHealthChoice, ActiveFlagIsSeparateFromChoiceAndReset);
    RUN_TEST_CASE(sithHealthChoice, SetValidatesAndStores);
    RUN_TEST_CASE(sithHealthChoice,
        RequestUseIsOneShotAndIgnoredWhileInactiveOrInvalid);
    RUN_TEST_CASE(sithHealthChoice, NewGameInventoryResetClearsChoiceButLevelChangeKeepsIt);
}
