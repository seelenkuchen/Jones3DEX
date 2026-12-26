// Added: the weapon wheel's healing item choice: valid ids, restore and reset, active flag,
// stepping through all ownership masks, the poison kit alone and new-game inventory reset.
#include <unity_fixture.h>

#include <string.h>

#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithInventory.h>

TEST_GROUP(sithHealthChoice);

static const int sithHealthChoiceTest_aOrder[SITHHEALTHCHOICE_NUMITEMS] = { 39, 49, 38, 48, 46 };

static int sithHealthChoiceTest_ExpectedNext(int startPos, int mask)
{
    for ( int i = startPos; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
    {
        if ( (mask & (1 << i)) != 0 )
        {
            return sithHealthChoiceTest_aOrder[i];
        }
    }
    return 0;
}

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

TEST(sithHealthChoice, GetNextWalksOwnedItemsForAllOwnershipMasks)
{
    for ( int mask = 0; mask < (1 << SITHHEALTHCHOICE_NUMITEMS); ++mask )
    {
        bool abOwned[SITHHEALTHCHOICE_NUMITEMS];
        for ( int i = 0; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
        {
            abOwned[i] = (mask & (1 << i)) != 0;
        }

        sithHealthChoice_Reset();

        // Automatic, then the owned items in heal order, then automatic.
        for ( int i = 0; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
        {
            if ( abOwned[i] )
            {
                const int current = sithHealthChoice_Get();
                TEST_ASSERT_EQUAL_INT(sithHealthChoiceTest_aOrder[i], sithHealthChoice_GetNext(abOwned));
                TEST_ASSERT_EQUAL_INT(current, sithHealthChoice_Get());
                sithHealthChoice_Step(abOwned);
                TEST_ASSERT_EQUAL_INT(sithHealthChoiceTest_aOrder[i], sithHealthChoice_Get());
            }
        }
        TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_GetNext(abOwned));
        sithHealthChoice_Step(abOwned);
        TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());

        // And the cycle starts again at the first owned item.
        const int first = sithHealthChoiceTest_ExpectedNext(0, mask);
        TEST_ASSERT_EQUAL_INT(first, sithHealthChoice_GetNext(abOwned));
        sithHealthChoice_Step(abOwned);
        TEST_ASSERT_EQUAL_INT(first, sithHealthChoice_Get());
    }

    // NULL ownership behaves like nothing owned.
    sithHealthChoice_Reset();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_GetNext(NULL));
    sithHealthChoice_Restore(39);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_GetNext(NULL));
}

TEST(sithHealthChoice, GetNextStartsAfterCurrentPositionEvenWhenNotOwned)
{
    for ( int mask = 0; mask < (1 << SITHHEALTHCHOICE_NUMITEMS); ++mask )
    {
        bool abOwned[SITHHEALTHCHOICE_NUMITEMS];
        for ( int i = 0; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
        {
            abOwned[i] = (mask & (1 << i)) != 0;
        }

        for ( int startPos = 0; startPos <= SITHHEALTHCHOICE_NUMITEMS; ++startPos )
        {
            const int current = startPos == 0 ? 0 : sithHealthChoiceTest_aOrder[startPos - 1];
            sithHealthChoice_Restore(current);
            TEST_ASSERT_EQUAL_INT(current, sithHealthChoice_Get());
            const int expected = sithHealthChoiceTest_ExpectedNext(startPos, mask);
            TEST_ASSERT_EQUAL_INT(expected, sithHealthChoice_GetNext(abOwned));
            TEST_ASSERT_EQUAL_INT(current, sithHealthChoice_Get());
        }
    }

    // A choice no longer owned still steps from its old position: 38 is index 2, so with 49
    // and 48 owned the next choice is 48.
    bool abOwned[SITHHEALTHCHOICE_NUMITEMS] = { false, true, false, true, false };
    sithHealthChoice_Restore(38);
    TEST_ASSERT_EQUAL_INT(48, sithHealthChoice_GetNext(abOwned));

    // The last position steps to automatic before the first owned item.
    sithHealthChoice_Restore(48);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_GetNext(abOwned));
    sithHealthChoice_Step(abOwned);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    sithHealthChoice_Step(abOwned);
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
}

TEST(sithHealthChoice, PoisonKitAloneStepsAfterTheAutomaticOrderAndBackToAutomatic)
{
    bool abOwned[SITHHEALTHCHOICE_NUMITEMS] = { false, false, false, false, true };
    sithHealthChoice_Reset();
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT, sithHealthChoice_GetNext(abOwned));
    sithHealthChoice_Step(abOwned);
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT, sithHealthChoice_Get());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_GetNext(abOwned));
    sithHealthChoice_Step(abOwned);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());

    // The fifth entry is the kit after the four automatic items in the wheel order.
    TEST_ASSERT_EQUAL_INT(46, sithHealthChoice_aItems[SITHHEALTHCHOICE_NUMAUTOITEMS]);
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
    RUN_TEST_CASE(sithHealthChoice, GetNextWalksOwnedItemsForAllOwnershipMasks);
    RUN_TEST_CASE(sithHealthChoice, GetNextStartsAfterCurrentPositionEvenWhenNotOwned);
    RUN_TEST_CASE(sithHealthChoice,
        PoisonKitAloneStepsAfterTheAutomaticOrderAndBackToAutomatic);
    RUN_TEST_CASE(sithHealthChoice, NewGameInventoryResetClearsChoiceButLevelChangeKeepsIt);
}
