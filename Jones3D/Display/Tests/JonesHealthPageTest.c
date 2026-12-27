// Added: the pure healing page rules: opening, pointing, mark, use, set and automatic toggle,
// the opening press, health over lighter, lighter back to weapons, closing and refusal, and the
// page-visit pointing requirement. The module is pure, so the test drives every frame directly.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesHealthPage.h>

#include <math.h>
#include <string.h>

TEST_GROUP(JonesHealthPage);

static const int JonesHealthPageTest_aItems[JONESHEALTHPAGE_NUMPLACES] =
{
    39, 49, 38, 48, 46,
};

static void JonesHealthPageTest_FillInput(JonesHealthPageInput* pInput)
{
    memset(pInput, 0, sizeof(*pInput));
    pInput->bWheelOpen = true;
    for ( int i = 0; i < JONESHEALTHPAGE_NUMPLACES; ++i )
    {
        pInput->aPlaces[i].bCarried = true;
        pInput->aPlaces[i].bUsable  = true;
    }
}

static void JonesHealthPageTest_PointAtPlace(JonesHealthPageInput* pInput, int place)
{
    const float degrees = (float)place * (360.0f / (float)JONESHEALTHPAGE_NUMPLACES);
    const float radians = degrees * 3.14159265358979323846f / 180.0f;
    pInput->stickX = sinf(radians);
    pInput->stickY = cosf(radians);
}

static JonesHealthPageResult JonesHealthPageTest_Update(JonesHealthPage* pPage,
    JonesHealthPageInput* pInput, JonesHealthPageOutput* pOutput)
{
    JonesHealthPageOutput output;
    const JonesHealthPageResult result = JonesHealthPage_Update(pPage, pInput, &output);
    if ( pOutput )
    {
        *pOutput = output;
    }
    return result;
}

static void JonesHealthPageTest_OpenPage(JonesHealthPage* pPage)
{
    JonesHealthPageInput input;
    JonesHealthPageTest_FillInput(&input);
    input.bHealthPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(pPage, &input, NULL));
    TEST_ASSERT_TRUE(pPage->bShown);
}

TEST_SETUP(JonesHealthPage)
{
}

TEST_TEAR_DOWN(JonesHealthPage)
{
}

TEST(JonesHealthPage, ItemsFollowTheHealingOrder)
{
    for ( int i = 0; i < JONESHEALTHPAGE_NUMPLACES; ++i )
    {
        TEST_ASSERT_EQUAL_INT(JonesHealthPageTest_aItems[i], JonesHealthPage_GetItem(i));
    }
    TEST_ASSERT_EQUAL_INT(0, JonesHealthPage_GetItem(-1));
    TEST_ASSERT_EQUAL_INT(0, JonesHealthPage_GetItem(JONESHEALTHPAGE_NUMPLACES));
}

TEST(JonesHealthPage, HealthPressOnWeaponPageOpensWithNothingMarkedAndDoesNotSet)
{
    JonesHealthPage page;
    JonesHealthPage_Reset(&page);
    TEST_ASSERT_FALSE(page.bShown);

    JonesHealthPageInput input;
    JonesHealthPageOutput output;
    JonesHealthPageTest_FillInput(&input);
    input.bHealthPressed = true;
    input.setItem        = 0;
    input.stickY         = 1.0f; // pointing at place 0 while opening
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);
    TEST_ASSERT_EQUAL_INT(0, output.itemId);
    TEST_ASSERT_TRUE(page.bShown);
    TEST_ASSERT_FALSE(page.pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(-1, page.pointing.pointedPlace);

    // A lighter press on the weapon page does nothing.
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_FillInput(&input);
    input.bLighterPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_FALSE(page.bShown);
}

TEST(JonesHealthPage, EveryPlacePointsAndReleasesUseItsItem)
{
    for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
    {
        JonesHealthPage page;
        JonesHealthPage_Reset(&page);
        JonesHealthPageTest_OpenPage(&page);

        JonesHealthPageInput input;
        JonesHealthPageOutput output;
        JonesHealthPageTest_FillInput(&input);
        JonesHealthPageTest_PointAtPlace(&input, place);
        TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
            JonesHealthPageTest_Update(&page, &input, &output));
        TEST_ASSERT_TRUE(page.pointing.bHasPointed);
        TEST_ASSERT_EQUAL_INT(place, page.pointing.pointedPlace);

        input.bReleasedOnPage = true;
        TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_USE,
            JonesHealthPageTest_Update(&page, &input, &output));
        TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_USE, output.result);
        TEST_ASSERT_EQUAL_INT(JonesHealthPageTest_aItems[place], output.itemId);
        TEST_ASSERT_FALSE(page.bShown);
    }
}

TEST(JonesHealthPage, PushedStickAtOpeningWaitsLikeTheWeaponWheel)
{
    JonesHealthPage page;
    JonesHealthPage_Reset(&page);

    JonesHealthPageInput input;
    JonesHealthPageOutput output;
    JonesHealthPageTest_FillInput(&input);
    input.bHealthPressed = true;
    JonesHealthPageTest_PointAtPlace(&input, 1);
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, NULL));
    TEST_ASSERT_TRUE(page.bShown);
    TEST_ASSERT_FALSE(page.pointing.bHasPointed);

    // Still pushed on the next frame: no mark yet.
    input.bHealthPressed = false;
    JonesHealthPageTest_PointAtPlace(&input, 1);
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_FALSE(page.pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(-1, page.pointing.pointedPlace);

    // Releasing while it still waits uses nothing.
    input.bReleasedOnPage = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);
    TEST_ASSERT_FALSE(page.bShown);

    // Turned more than 20 degrees from the opening direction points on that frame.
    JonesHealthPage_Reset(&page);
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_FillInput(&input);
    input.bHealthPressed = true;
    JonesHealthPageTest_PointAtPlace(&input, 0);
    JonesHealthPageTest_Update(&page, &input, NULL);
    input.bHealthPressed = false;
    input.bReleasedOnPage = false;
    const float degrees = 25.0f;
    const float radians = degrees * 3.14159265358979323846f / 180.0f;
    input.stickX = sinf(radians);
    input.stickY = cosf(radians);
    JonesHealthPageTest_Update(&page, &input, &output);
    TEST_ASSERT_TRUE(page.pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(0, page.pointing.pointedPlace);
}

TEST(JonesHealthPage, CentreKeepsTheLastMarkAndUseNeedsAUsablePlace)
{
    JonesHealthPage page;
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_OpenPage(&page);

    JonesHealthPageInput input;
    JonesHealthPageOutput output;
    JonesHealthPageTest_FillInput(&input);
    JonesHealthPageTest_PointAtPlace(&input, 2);
    JonesHealthPageTest_Update(&page, &input, NULL);
    TEST_ASSERT_EQUAL_INT(2, page.pointing.pointedPlace);

    // Centre keeps the mark and releases the item.
    input.stickX = 0.0f;
    input.stickY = 0.0f;
    JonesHealthPageTest_Update(&page, &input, NULL);
    TEST_ASSERT_EQUAL_INT(2, page.pointing.pointedPlace);
    TEST_ASSERT_TRUE(page.pointing.bHasPointed);

    input.bReleasedOnPage = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_USE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(38, output.itemId);

    // Without a mark a release uses nothing.
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_OpenPage(&page);
    JonesHealthPageTest_FillInput(&input);
    input.bReleasedOnPage = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);

    // A marked place that is not usable uses nothing.
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_OpenPage(&page);
    JonesHealthPageTest_FillInput(&input);
    JonesHealthPageTest_PointAtPlace(&input, 2);
    JonesHealthPageTest_Update(&page, &input, NULL);
    input.aPlaces[2].bUsable = false;
    input.bReleasedOnPage = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);
}

TEST(JonesHealthPage, SetNeedsAMarkAndACarriedItemAndTogglesTheSetItemToAutomatic)
{
    JonesHealthPage page;
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_OpenPage(&page);

    JonesHealthPageInput input;
    JonesHealthPageOutput output;
    JonesHealthPageTest_FillInput(&input);
    input.bHealthPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);
    input.bHealthPressed = false;

    // Mark place 1 (49) and set it.
    JonesHealthPageTest_PointAtPlace(&input, 1);
    JonesHealthPageTest_Update(&page, &input, NULL);
    input.bHealthPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_SET,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_SET, output.result);
    TEST_ASSERT_EQUAL_INT(49, output.itemId);
    input.bHealthPressed = false;

    // Releasing right after a set uses nothing.
    input.bReleasedOnPage = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);

    // The already set item answers 0, also when it is used up.
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_OpenPage(&page);
    JonesHealthPageTest_FillInput(&input);
    input.setItem = 39;
    JonesHealthPageTest_PointAtPlace(&input, 0);
    JonesHealthPageTest_Update(&page, &input, NULL);
    input.aPlaces[0].bCarried = false;
    input.bHealthPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_SET,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(0, output.itemId);

    // A different item that is not carried does nothing.
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_OpenPage(&page);
    JonesHealthPageTest_FillInput(&input);
    input.setItem = 39;
    input.aPlaces[1].bCarried = false;
    input.aPlaces[1].bUsable  = false;
    JonesHealthPageTest_PointAtPlace(&input, 1);
    JonesHealthPageTest_Update(&page, &input, NULL);
    input.bHealthPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);
}

TEST(JonesHealthPage, SetThenPointElsewhereReleasesTheNewItemAndSetThenReleaseUsesNothing)
{
    JonesHealthPage page;
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_OpenPage(&page);

    JonesHealthPageInput input;
    JonesHealthPageOutput output;
    JonesHealthPageTest_FillInput(&input);
    JonesHealthPageTest_PointAtPlace(&input, 0);
    JonesHealthPageTest_Update(&page, &input, NULL);
    input.bHealthPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_SET,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(39, output.itemId);
    input.bHealthPressed = false;

    // Move the mark to place 2 (38): the set no longer blocks use of the new place.
    JonesHealthPageTest_PointAtPlace(&input, 2);
    JonesHealthPageTest_Update(&page, &input, NULL);
    TEST_ASSERT_EQUAL_INT(2, page.pointing.pointedPlace);
    input.bReleasedOnPage = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_USE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(38, output.itemId);

    // Set then release on the same mark uses nothing.
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_OpenPage(&page);
    JonesHealthPageTest_FillInput(&input);
    JonesHealthPageTest_PointAtPlace(&input, 1);
    JonesHealthPageTest_Update(&page, &input, NULL);
    input.bHealthPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_SET,
        JonesHealthPageTest_Update(&page, &input, &output));
    input.bHealthPressed = false;
    input.bReleasedOnPage = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);
}

TEST(JonesHealthPage, HealthWinsOverLighterAndTheOpeningPressDoesNotSet)
{
    JonesHealthPage page;
    JonesHealthPage_Reset(&page);

    // Both edges on the weapon page: health opens the page.
    JonesHealthPageInput input;
    JonesHealthPageOutput output;
    JonesHealthPageTest_FillInput(&input);
    input.bHealthPressed  = true;
    input.bLighterPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_TRUE(page.bShown);
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);

    // Both edges on the healing page: health sets and lighter does not close the page.
    JonesHealthPageTest_FillInput(&input);
    JonesHealthPageTest_PointAtPlace(&input, 0);
    JonesHealthPageTest_Update(&page, &input, NULL);
    input.bHealthPressed  = true;
    input.bLighterPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_SET,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(39, output.itemId);
    TEST_ASSERT_TRUE(page.bShown);

    // An opening health press never also sets, even with both edges.
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_FillInput(&input);
    input.bHealthPressed  = true;
    input.bLighterPressed = true;
    input.setItem         = 39;
    JonesHealthPageTest_PointAtPlace(&input, 0);
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);
    TEST_ASSERT_TRUE(page.bShown);
}

TEST(JonesHealthPage, LighterGoesBackToWeaponsAndTheNextVisitStartsFresh)
{
    JonesHealthPage page;
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_OpenPage(&page);

    JonesHealthPageInput input;
    JonesHealthPageOutput output;
    JonesHealthPageTest_FillInput(&input);
    JonesHealthPageTest_PointAtPlace(&input, 3);
    JonesHealthPageTest_Update(&page, &input, NULL);
    TEST_ASSERT_EQUAL_INT(3, page.pointing.pointedPlace);

    input.bLighterPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_FALSE(page.bShown);
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);

    // Reopening with the stick still pushed waits and has no mark from the old visit.
    input.bLighterPressed = false;
    input.bHealthPressed  = true;
    JonesHealthPageTest_PointAtPlace(&input, 3);
    JonesHealthPageTest_Update(&page, &input, NULL);
    TEST_ASSERT_TRUE(page.bShown);
    TEST_ASSERT_FALSE(page.pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(-1, page.pointing.pointedPlace);

    input.bHealthPressed = false;
    JonesHealthPageTest_PointAtPlace(&input, 3);
    JonesHealthPageTest_Update(&page, &input, NULL);
    TEST_ASSERT_FALSE(page.pointing.bHasPointed);
    input.bReleasedOnPage = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
}

TEST(JonesHealthPage, ClosingOrRefusingTheWheelClosesThePageWithoutAnAction)
{
    JonesHealthPage page;
    JonesHealthPage_Reset(&page);
    JonesHealthPageTest_OpenPage(&page);

    JonesHealthPageInput input;
    JonesHealthPageOutput output;
    JonesHealthPageTest_FillInput(&input);
    JonesHealthPageTest_PointAtPlace(&input, 0);
    JonesHealthPageTest_Update(&page, &input, NULL);

    input.bWheelOpen      = false;
    input.bReleasedOnPage = true;
    input.bHealthPressed  = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE, output.result);
    TEST_ASSERT_FALSE(page.bShown);
    TEST_ASSERT_FALSE(page.pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(-1, page.pointing.pointedPlace);

    // A closed page also ignores edges while the wheel is closed.
    input.bHealthPressed = true;
    TEST_ASSERT_EQUAL_INT(JONESHEALTHPAGE_RESULT_NONE,
        JonesHealthPageTest_Update(&page, &input, &output));
    TEST_ASSERT_FALSE(page.bShown);
}

TEST_GROUP_RUNNER(JonesHealthPage)
{
    RUN_TEST_CASE(JonesHealthPage, ItemsFollowTheHealingOrder);
    RUN_TEST_CASE(JonesHealthPage,
        HealthPressOnWeaponPageOpensWithNothingMarkedAndDoesNotSet);
    RUN_TEST_CASE(JonesHealthPage, EveryPlacePointsAndReleasesUseItsItem);
    RUN_TEST_CASE(JonesHealthPage, PushedStickAtOpeningWaitsLikeTheWeaponWheel);
    RUN_TEST_CASE(JonesHealthPage, CentreKeepsTheLastMarkAndUseNeedsAUsablePlace);
    RUN_TEST_CASE(JonesHealthPage,
        SetNeedsAMarkAndACarriedItemAndTogglesTheSetItemToAutomatic);
    RUN_TEST_CASE(JonesHealthPage,
        SetThenPointElsewhereReleasesTheNewItemAndSetThenReleaseUsesNothing);
    RUN_TEST_CASE(JonesHealthPage, HealthWinsOverLighterAndTheOpeningPressDoesNotSet);
    RUN_TEST_CASE(JonesHealthPage, LighterGoesBackToWeaponsAndTheNextVisitStartsFresh);
    RUN_TEST_CASE(JonesHealthPage,
        ClosingOrRefusingTheWheelClosesThePageWithoutAnAction);
}

static void JonesHealthPageTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesHealthPage);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesHealthPageTest_RunAllTests);
}
