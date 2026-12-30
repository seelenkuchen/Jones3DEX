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

TEST(JonesItemRowLayout, GapsHitNothingAndSlideOffsetShiftsOnlyPositions)
{
    const int count = 5;
    const int selected = 2;
    const float width = 640.0f;
    const float height = JONESITEMROWLAYOUT_CANVAS_HEIGHT;
    JonesItemRowRect aLeft[5];
    JonesItemRowRect aRight[5];
    JonesItemRowRect aSlide[5];

    for ( int i = 0; i < count; ++i )
    {
        TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(count, selected, -1.0f, i, width,
            height, &aLeft[i]));
        TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(count, selected, 0.0f, i, width,
            height, &aRight[i]));
        TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(count, selected, 1.0f, i, width,
            height, &aSlide[i]));
    }

    const float step = JONESITEMROWLAYOUT_CELL_STEP * (height / JONESITEMROWLAYOUT_CANVAS_HEIGHT);
    for ( int i = 0; i < count; ++i )
    {
        TEST_ASSERT_EQUAL_FLOAT(aRight[i].width, aSlide[i].width);
        TEST_ASSERT_EQUAL_FLOAT(aRight[i].width, aLeft[i].width);
        TEST_ASSERT_FLOAT_WITHIN(0.001f, aRight[i].x + step, aSlide[i].x);
        TEST_ASSERT_FLOAT_WITHIN(0.001f, aRight[i].x - step, aLeft[i].x);
        TEST_ASSERT_EQUAL_FLOAT(aRight[i].y, aSlide[i].y);
        TEST_ASSERT_EQUAL_FLOAT(aRight[i].y, aLeft[i].y);

        const float centerX = aSlide[i].x + aSlide[i].width * 0.5f;
        const float centerY = aSlide[i].y + aSlide[i].height * 0.5f;
        TEST_ASSERT_EQUAL_INT(i, JonesItemRowLayout_HitTest(count, selected, 1.0f,
            width, height, centerX, centerY));
    }

    // The selected cell stays the larger one at offset zero and with a slide.
    TEST_ASSERT_EQUAL_FLOAT(JONESITEMROWLAYOUT_SELECTED_SIZE, aSlide[selected].width);
    TEST_ASSERT_EQUAL_FLOAT(JONESITEMROWLAYOUT_CELL_SIZE, aSlide[selected - 1].width);

    // The gap between the selected cell and its right neighbour hits nothing.
    const float gapX = (aRight[selected].x + aRight[selected].width + aRight[selected + 1].x) * 0.5f;
    const float centerY = aRight[selected].y + aRight[selected].height * 0.5f;
    TEST_ASSERT_EQUAL_INT(-1, JonesItemRowLayout_HitTest(count, selected, 0.0f,
        width, height, gapX, centerY));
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
    RUN_TEST_CASE(JonesItemRowLayout, GapsHitNothingAndSlideOffsetShiftsOnlyPositions);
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
