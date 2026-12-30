// Added: the new inventory item row's one-line layout: one row, centred selected cell at 1.25
// size, no overlap, gaps, pointer round trip, slide offset and invalid input for 1, 5 and 40 items
// at 4:3, 16:9 and 21:9.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesItemRowLayout.h>

#include <math.h>
#include <std/General/stdUtil.h>

TEST_GROUP(JonesItemRowLayout);

TEST_SETUP(JonesItemRowLayout)
{
}

TEST_TEAR_DOWN(JonesItemRowLayout)
{
}

static void JonesItemRowLayoutTest_ExpectRow(int itemCount, int selectedIndex,
    float canvasWidth, float canvasHeight)
{
    JonesItemRowRect aRects[64];
    TEST_ASSERT_TRUE(itemCount >= 1 && itemCount <= (int)STD_ARRAYLEN(aRects));

    const float scale = canvasHeight / JONESITEMROWLAYOUT_CANVAS_HEIGHT;
    const float cellSize = JONESITEMROWLAYOUT_CELL_SIZE * scale;
    const float selectedSize = JONESITEMROWLAYOUT_SELECTED_SIZE * scale;
    const float gap = JONESITEMROWLAYOUT_GAP * scale;
    const float rowCenterY = JONESITEMROWLAYOUT_ROW_CENTER_Y * scale;

    bool bHasOffscreen = false;
    for ( int i = 0; i < itemCount; ++i )
    {
        TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(itemCount, selectedIndex, 0.0f, i,
            canvasWidth, canvasHeight, &aRects[i]));
        const JonesItemRowRect* pRect = &aRects[i];
        const float centerX = pRect->x + pRect->width * 0.5f;
        const float centerY = pRect->y + pRect->height * 0.5f;

        // Every cell sits on the same horizontal line and keeps its full size.
        TEST_ASSERT_EQUAL_FLOAT(rowCenterY, centerY);
        TEST_ASSERT_EQUAL_FLOAT(i == selectedIndex ? selectedSize : cellSize, pRect->width);
        TEST_ASSERT_EQUAL_FLOAT(i == selectedIndex ? selectedSize : cellSize, pRect->height);

        if ( i == selectedIndex )
        {
            TEST_ASSERT_EQUAL_FLOAT(canvasWidth * 0.5f, centerX);
        }
        else
        {
            TEST_ASSERT_TRUE(i < selectedIndex ? centerX < canvasWidth * 0.5f
                : centerX > canvasWidth * 0.5f);
        }

        if ( centerX >= 0.0f && centerX < canvasWidth )
        {
            TEST_ASSERT_EQUAL_INT(i, JonesItemRowLayout_HitTest(itemCount, selectedIndex, 0.0f,
                canvasWidth, canvasHeight, centerX, centerY));
        }
        else
        {
            bHasOffscreen = true;
        }

        if ( i > 0 )
        {
            const JonesItemRowRect* pPrev = &aRects[i - 1];
            TEST_ASSERT_FLOAT_WITHIN(0.001f, gap, pRect->x - (pPrev->x + pPrev->width));
        }
    }

    // No two cells overlap, and 40 items at 4:3 extend past the canvas rather than wrap.
    for ( int i = 0; i < itemCount; ++i )
    {
        for ( int j = i + 1; j < itemCount; ++j )
        {
            const JonesItemRowRect* pA = &aRects[i];
            const JonesItemRowRect* pB = &aRects[j];
            TEST_ASSERT_TRUE(pA->x + pA->width <= pB->x + 0.001f
                || pB->x + pB->width <= pA->x + 0.001f
                || pA->y + pA->height <= pB->y + 0.001f
                || pB->y + pB->height <= pA->y + 0.001f);
        }
    }
    if ( itemCount == 40 )
    {
        TEST_ASSERT_TRUE(bHasOffscreen);
    }
}

TEST(JonesItemRowLayout, SelectionFirstMiddleAndLastAtThreeAspectRatios)
{
    static const int aCounts[] = { 1, 5, 40 };
    static const float aWidths[] = {
        640.0f,
        480.0f * 16.0f / 9.0f,
        480.0f * 21.0f / 9.0f,
    };
    const float height = JONESITEMROWLAYOUT_CANVAS_HEIGHT;

    for ( size_t c = 0; c < STD_ARRAYLEN(aCounts); ++c )
    {
        const int count = aCounts[c];
        const int aSelections[] = { 0, count / 2, count - 1 };
        for ( size_t s = 0; s < STD_ARRAYLEN(aSelections); ++s )
        {
            for ( size_t w = 0; w < STD_ARRAYLEN(aWidths); ++w )
            {
                JonesItemRowLayoutTest_ExpectRow(count, aSelections[s], aWidths[w], height);
            }
        }
    }
}

TEST(JonesItemRowLayout, GapsHitNothingAndFractionalSlideUsesTheDrawnRectangles)
{
    const int count = 5;
    const int selected = 2;
    const float width = 640.0f;
    const float height = JONESITEMROWLAYOUT_CANVAS_HEIGHT;
    JonesItemRowRect aRest[5];
    JonesItemRowRect aHalf[5];

    for ( int i = 0; i < count; ++i )
    {
        TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(count, selected, 0.0f, i, width,
            height, &aRest[i]));
        TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(count, selected, 0.5f, i, width,
            height, &aHalf[i]));
    }

    for ( int i = 0; i < count; ++i )
    {
        TEST_ASSERT_EQUAL_FLOAT(aRest[i].y + aRest[i].height * 0.5f,
            aHalf[i].y + aHalf[i].height * 0.5f);
        const float centerX = aHalf[i].x + aHalf[i].width * 0.5f;
        const float centerY = aHalf[i].y + aHalf[i].height * 0.5f;
        TEST_ASSERT_EQUAL_INT(i, JonesItemRowLayout_HitTest(count, selected, 0.5f,
            width, height, centerX, centerY));
    }

    // At rest the selected cell is 60 and its first neighbours are 48, 57 away.
    TEST_ASSERT_EQUAL_FLOAT(JONESITEMROWLAYOUT_SELECTED_SIZE, aRest[selected].width);
    TEST_ASSERT_EQUAL_FLOAT(JONESITEMROWLAYOUT_CELL_SIZE, aRest[selected - 1].width);
    TEST_ASSERT_EQUAL_FLOAT(JONESITEMROWLAYOUT_CELL_SIZE, aRest[selected + 1].width);
    const float restCenter = width * 0.5f;
    TEST_ASSERT_EQUAL_FLOAT(restCenter,
        aRest[selected].x + aRest[selected].width * 0.5f);
    TEST_ASSERT_EQUAL_FLOAT(restCenter + JONESITEMROWLAYOUT_NEIGHBOR_DISTANCE,
        aRest[selected + 1].x + aRest[selected + 1].width * 0.5f);
    TEST_ASSERT_EQUAL_FLOAT(restCenter + JONESITEMROWLAYOUT_NEIGHBOR_DISTANCE
        + JONESITEMROWLAYOUT_CELL_STEP,
        aRest[selected + 2].x + aRest[selected + 2].width * 0.5f);

    // The gap between the selected cell and its right neighbour hits nothing.
    const float gapX = (aRest[selected].x + aRest[selected].width + aRest[selected + 1].x) * 0.5f;
    const float centerY = aRest[selected].y + aRest[selected].height * 0.5f;
    TEST_ASSERT_EQUAL_INT(-1, JonesItemRowLayout_HitTest(count, selected, 0.0f,
        width, height, gapX, centerY));
}

TEST(JonesItemRowLayout, SlideOffsetOneWithTheNextSelectionEqualsThePreviousRest)
{
    const int count = 7;
    const float width = 480.0f * 16.0f / 9.0f;
    const float height = JONESITEMROWLAYOUT_CANVAS_HEIGHT;
    for ( int selected = 0; selected < count - 1; ++selected )
    {
        for ( int i = 0; i < count; ++i )
        {
            JonesItemRowRect rest;
            JonesItemRowRect slid;
            TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(count, selected, 0.0f, i, width,
                height, &rest));
            TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(count, selected + 1, 1.0f, i, width,
                height, &slid));
            TEST_ASSERT_FLOAT_WITHIN(0.001f, rest.x, slid.x);
            TEST_ASSERT_FLOAT_WITHIN(0.001f, rest.y, slid.y);
            TEST_ASSERT_FLOAT_WITHIN(0.001f, rest.width, slid.width);
            TEST_ASSERT_FLOAT_WITHIN(0.001f, rest.height, slid.height);
        }
    }
}

TEST(JonesItemRowLayout, NeighbourSeamIsThreeUnitsAtRestAndWhileSliding)
{
    const int count = 5;
    const int selected = 2;
    const float width = 640.0f;
    const float height = JONESITEMROWLAYOUT_CANVAS_HEIGHT;
    TEST_ASSERT_EQUAL_FLOAT(3.0f, JONESITEMROWLAYOUT_GAP);
    for ( int step = -8; step <= 8; ++step )
    {
        const float slideOffset = (float)step / 8.0f;
        JonesItemRowRect aPrev;
        TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(count, selected, slideOffset, 0,
            width, height, &aPrev));
        for ( int i = 1; i < count; ++i )
        {
            JonesItemRowRect rect;
            TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(count, selected, slideOffset, i,
                width, height, &rect));
            // Neighbours never overlap and keep the 3-unit seam at any slide offset.
            TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.0f, rect.x - (aPrev.x + aPrev.width));
            TEST_ASSERT_TRUE(rect.width >= JONESITEMROWLAYOUT_CELL_SIZE - 0.001f);
            TEST_ASSERT_TRUE(rect.width <= JONESITEMROWLAYOUT_SELECTED_SIZE + 0.001f);
            TEST_ASSERT_EQUAL_FLOAT(aPrev.y + aPrev.height * 0.5f,
                rect.y + rect.height * 0.5f);
            aPrev = rect;
        }
    }
}

TEST(JonesItemRowLayout, InvalidInputsAndOutsideCanvasAreRejected)
{
    JonesItemRowRect rect;
    const float width = 640.0f;
    const float height = JONESITEMROWLAYOUT_CANVAS_HEIGHT;
    TEST_ASSERT_FALSE(JonesItemRowLayout_GetRect(0, 0, 0.0f, 0, width, height, &rect));
    TEST_ASSERT_FALSE(JonesItemRowLayout_GetRect(3, -1, 0.0f, 0, width, height, &rect));
    TEST_ASSERT_FALSE(JonesItemRowLayout_GetRect(3, 3, 0.0f, 0, width, height, &rect));
    TEST_ASSERT_FALSE(JonesItemRowLayout_GetRect(3, 0, 0.0f, -1, width, height, &rect));
    TEST_ASSERT_FALSE(JonesItemRowLayout_GetRect(3, 0, 0.0f, 3, width, height, &rect));
    TEST_ASSERT_FALSE(JonesItemRowLayout_GetRect(3, 0, NAN, 0, width, height, &rect));
    TEST_ASSERT_FALSE(JonesItemRowLayout_GetRect(3, 0, INFINITY, 0, width, height, &rect));
    TEST_ASSERT_FALSE(JonesItemRowLayout_GetRect(3, 0, 0.0f, 0, 0.0f, height, &rect));
    TEST_ASSERT_FALSE(JonesItemRowLayout_GetRect(3, 0, 0.0f, 0, width, 0.0f, &rect));
    TEST_ASSERT_FALSE(JonesItemRowLayout_GetRect(3, 0, 0.0f, 0, NAN, height, &rect));
    TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(3, 0, 0.0f, 0, width, height, NULL));

    TEST_ASSERT_EQUAL_INT(-1, JonesItemRowLayout_HitTest(0, 0, 0.0f, width, height,
        100.0f, 100.0f));
    TEST_ASSERT_EQUAL_INT(-1, JonesItemRowLayout_HitTest(3, 3, 0.0f, width, height,
        100.0f, 100.0f));
    TEST_ASSERT_EQUAL_INT(-1, JonesItemRowLayout_HitTest(3, 0, 0.0f, width, height,
        NAN, 240.0f));
    TEST_ASSERT_EQUAL_INT(-1, JonesItemRowLayout_HitTest(3, 0, 0.0f, width, height,
        -1.0f, 240.0f));
    TEST_ASSERT_EQUAL_INT(-1, JonesItemRowLayout_HitTest(3, 0, 0.0f, width, height,
        width, 240.0f));
    TEST_ASSERT_EQUAL_INT(-1, JonesItemRowLayout_HitTest(3, 0, 0.0f, width, height,
        320.0f, -1.0f));
    TEST_ASSERT_EQUAL_INT(-1, JonesItemRowLayout_HitTest(3, 0, 0.0f, width, height,
        320.0f, height));
}

TEST_GROUP_RUNNER(JonesItemRowLayout)
{
    RUN_TEST_CASE(JonesItemRowLayout, SelectionFirstMiddleAndLastAtThreeAspectRatios);
    RUN_TEST_CASE(JonesItemRowLayout, GapsHitNothingAndFractionalSlideUsesTheDrawnRectangles);
    RUN_TEST_CASE(JonesItemRowLayout, SlideOffsetOneWithTheNextSelectionEqualsThePreviousRest);
    RUN_TEST_CASE(JonesItemRowLayout, NeighbourSeamIsThreeUnitsAtRestAndWhileSliding);
    RUN_TEST_CASE(JonesItemRowLayout, InvalidInputsAndOutsideCanvasAreRejected);
}

static void JonesItemRowLayoutTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesItemRowLayout);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesItemRowLayoutTest_RunAllTests);
}
