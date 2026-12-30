// Added: the pure inventory item row state: moving and its ends, clicks, use and refusal, close,
// the single item, the empty row and out-of-range clicks. The module is pure, so it is compiled
// directly and driven frame by frame.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesItemRow.h>

#include <string.h>

TEST_GROUP(JonesItemRow);

static void JonesItemRowTest_Fill(JonesItemRow* pRow, int count)
{
    JonesItemRow_Clear(pRow);
    pRow->numItems = count;
    for ( int i = 0; i < count; ++i )
    {
        JonesItemRowItem* pItem = &pRow->aItems[i];
        pItem->menuId       = JONESHUD_MENU_INVITEM_ZIPPO + i;
        pItem->inventoryId  = 100 + i;
        pItem->pNameKey     = "KEY";
        pItem->count        = 0;
        pItem->bBlocked     = false;
        pItem->bIsWeaponItem = false;
        pItem->bInHand       = false;
    }
    pRow->selectedIndex = count > 0 ? 0 : -1;
}

static JonesItemRowResult JonesItemRowTest_Update(JonesItemRow* pRow,
    const JonesItemRowInput* pInput, JonesItemRowOutput* pOutput)
{
    JonesItemRowOutput output;
    const JonesItemRowResult result = JonesItemRow_Update(pRow, pInput, &output);
    if ( pOutput )
    {
        *pOutput = output;
    }
    return result;
}

TEST_SETUP(JonesItemRow)
{
}

TEST_TEAR_DOWN(JonesItemRow)
{
}

TEST(JonesItemRow, StepsStopAtBothEndsAndNeverWrap)
{
    JonesItemRow row;
    JonesItemRowTest_Fill(&row, 4);
    JonesItemRowInput input;
    JonesItemRowOutput output;
    memset(&input, 0, sizeof(input));
    input.clickedIndex = -1;

    input.steps = -1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE, output.result);
    TEST_ASSERT_EQUAL_INT(-1, output.index);

    input.steps = 2;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_MOVED,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(2, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(2, output.index);

    input.steps = 100;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_MOVED,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(3, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(3, output.index);

    input.steps = 1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(3, row.selectedIndex);

    input.steps = -100;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_MOVED,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(0, output.index);

    input.steps = 0;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);
}

TEST(JonesItemRow, ClickingAnotherSelectsAndClickingTheSelectedUses)
{
    JonesItemRow row;
    JonesItemRowTest_Fill(&row, 3);
    JonesItemRowInput input;
    JonesItemRowOutput output;
    memset(&input, 0, sizeof(input));

    input.clickedIndex = 2;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_MOVED,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(2, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(2, output.index);

    input.clickedIndex = 2;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_USE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(2, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(2, output.index);
    TEST_ASSERT_EQUAL_INT(3, row.numItems);

    // bUse uses the selected item too.
    input.clickedIndex = -1;
    input.bUse = true;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_USE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(2, output.index);
}

TEST(JonesItemRow, UsingABlockedItemIsRefusedAndStaysOpen)
{
    JonesItemRow row;
    JonesItemRowTest_Fill(&row, 2);
    row.aItems[0].bBlocked = true;
    JonesItemRowInput input;
    JonesItemRowOutput output;
    memset(&input, 0, sizeof(input));
    input.clickedIndex = -1;

    input.bUse = true;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_REFUSED,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(0, output.index);
    TEST_ASSERT_EQUAL_INT(2, row.numItems);

    input.bUse = false;
    input.clickedIndex = 0;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_REFUSED,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);

    // The unblocked second item still uses.
    input.clickedIndex = 1;
    input.bUse = true;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_MOVED,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(1, row.selectedIndex);
    input.clickedIndex = -1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_USE,
        JonesItemRowTest_Update(&row, &input, &output));
}

TEST(JonesItemRow, CloseWinsOverOtherInputs)
{
    JonesItemRow row;
    JonesItemRowTest_Fill(&row, 3);
    JonesItemRowInput input;
    JonesItemRowOutput output;
    memset(&input, 0, sizeof(input));
    input.steps        = 1;
    input.clickedIndex = 2;
    input.bUse         = true;
    input.bClose       = true;

    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_CLOSE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_CLOSE, output.result);
    TEST_ASSERT_EQUAL_INT(-1, output.index);
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);
}

TEST(JonesItemRow, ASingleItemCannotMoveAndStillUsesOrCloses)
{
    JonesItemRow row;
    JonesItemRowTest_Fill(&row, 1);
    JonesItemRowInput input;
    JonesItemRowOutput output;
    memset(&input, 0, sizeof(input));
    input.clickedIndex = -1;
    input.steps        = 1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);

    input.steps = -1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));
    input.steps = 0;
    input.bUse  = true;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_USE,
        JonesItemRowTest_Update(&row, &input, &output));
    input.bUse   = false;
    input.bClose = true;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_CLOSE,
        JonesItemRowTest_Update(&row, &input, &output));
}

TEST(JonesItemRow, ClickingTheSelectedItemSelectsNothingNew)
{
    JonesItemRow row;
    JonesItemRowTest_Fill(&row, 2);
    row.selectedIndex = 1;
    JonesItemRowInput input;
    JonesItemRowOutput output;
    memset(&input, 0, sizeof(input));
    input.clickedIndex = 1;
    input.bUse         = true; // the click's use and bUse agree on the selected item
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_USE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(1, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(1, output.index);
}

TEST(JonesItemRow, ClicksOutOfRangeAreIgnored)
{
    JonesItemRow row;
    JonesItemRowTest_Fill(&row, 3);
    row.selectedIndex = 1;
    JonesItemRowInput input;
    JonesItemRowOutput output;
    memset(&input, 0, sizeof(input));

    input.clickedIndex = -1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(1, row.selectedIndex);

    input.clickedIndex = 3;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(1, row.selectedIndex);

    input.clickedIndex = 99;
    input.steps        = 1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_MOVED,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(2, row.selectedIndex);

    // An out-of-range click does not stop bUse from using the selection.
    row.selectedIndex  = 0;
    input.clickedIndex = -5;
    input.steps        = 0;
    input.bUse         = true;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_USE,
        JonesItemRowTest_Update(&row, &input, &output));
}

TEST(JonesItemRow, EmptyRowClosesOnlyOnClose)
{
    JonesItemRow row;
    JonesItemRowTest_Fill(&row, 0);

    JonesItemRowInput input;
    JonesItemRowOutput output;

    // A NULL input, no input, steps, a click and a use leave the empty row open.
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, NULL, &output));
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE, output.result);
    TEST_ASSERT_EQUAL_INT(-1, output.index);

    memset(&input, 0, sizeof(input));
    input.clickedIndex = -1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(-1, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(0, row.numItems);

    memset(&input, 0, sizeof(input));
    input.steps        = 1;
    input.clickedIndex = -1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));

    memset(&input, 0, sizeof(input));
    input.steps        = -3;
    input.clickedIndex = -1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));

    memset(&input, 0, sizeof(input));
    input.clickedIndex = 0; // the empty row has no item to click
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));

    memset(&input, 0, sizeof(input));
    input.clickedIndex = -1;
    input.bUse         = true;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRowTest_Update(&row, &input, &output));

    // Only bClose closes the empty row.
    input.bUse   = false;
    input.bClose = true;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_CLOSE,
        JonesItemRowTest_Update(&row, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_CLOSE, output.result);
    TEST_ASSERT_EQUAL_INT(-1, output.index);
    TEST_ASSERT_EQUAL_INT(-1, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(0, row.numItems);
}

TEST(JonesItemRow, NullInputAndOutputAreSafe)
{
    JonesItemRow row;
    JonesItemRowTest_Fill(&row, 2);
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRow_Update(&row, NULL, NULL));
    JonesItemRowInput input;
    memset(&input, 0, sizeof(input));
    input.clickedIndex = 1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_MOVED,
        JonesItemRow_Update(&row, &input, NULL));
    TEST_ASSERT_EQUAL_INT(1, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_NONE,
        JonesItemRow_Update(NULL, &input, NULL));
    JonesItemRow_Clear(NULL);
}

TEST_GROUP_RUNNER(JonesItemRow)
{
    RUN_TEST_CASE(JonesItemRow, StepsStopAtBothEndsAndNeverWrap);
    RUN_TEST_CASE(JonesItemRow, ClickingAnotherSelectsAndClickingTheSelectedUses);
    RUN_TEST_CASE(JonesItemRow, UsingABlockedItemIsRefusedAndStaysOpen);
    RUN_TEST_CASE(JonesItemRow, CloseWinsOverOtherInputs);
    RUN_TEST_CASE(JonesItemRow, ASingleItemCannotMoveAndStillUsesOrCloses);
    RUN_TEST_CASE(JonesItemRow, ClickingTheSelectedItemSelectsNothingNew);
    RUN_TEST_CASE(JonesItemRow, ClicksOutOfRangeAreIgnored);
    RUN_TEST_CASE(JonesItemRow, EmptyRowClosesOnlyOnClose);
    RUN_TEST_CASE(JonesItemRow, NullInputAndOutputAreSafe);
}

static void JonesItemRowTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesItemRow);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesItemRowTest_RunAllTests);
}
