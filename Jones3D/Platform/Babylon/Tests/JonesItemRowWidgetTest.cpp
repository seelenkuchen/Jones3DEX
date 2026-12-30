// Added: the new inventory row's drawing, layout, image lifetime and background tests. They
// drive the real row session, widget and backdrop image path with a Null render device and
// synthetic paused-frame pixels, so positions, frames, dimming, counts, sliding, long German
// names, aspect ratios, image lifetimes and the background need no game files or GPU.
#include "JonesItemRowWidgetTestSupport.h"

using namespace ItemRowWidgetTest;

TEST_CASE("the row layout describes cells, frames, blocked items and counts")
{
    RowTest test;
    ResetItems(5);
    g_startSelected = 2;
    g_items[0].count = 3;
    g_items[3].count = 7;
    g_items[1].bBlocked = true;
    g_items[2].pNameKey = "JONES_STR_INV_CHALK";
    test.SetIconIds();
    JonesUiTest_SetString("JONES_STR_INV_CHALK", "Chalk");
    JonesItemRowMenu_Open();

    JonesHudWidgetFrame frame = test.Frame();
    test.PrepareUntilStable(frame);

    JonesItemRowCellForTest aCells[JONESITEMROW_MAX_ITEMS];
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 16u) == 5u);

    for ( int i = 0; i < 5; ++i )
    {
        const JonesItemRowCellForTest& cell = aCells[i];
        CHECK(cell.index == i);
        CHECK(cell.rect.y == 240.0f - cell.rect.height * 0.5f);
        CHECK(cell.bHasFrameImage);
        CHECK(cell.frameAlpha == doctest::Approx(cell.bBlocked ? 0.85f * 0.35f : 0.85f));
        if ( i == 2 )
        {
            CHECK(cell.bSelected);
            CHECK(cell.rect.width == JONESITEMROWLAYOUT_SELECTED_SIZE);
            CHECK(cell.rect.x + cell.rect.width * 0.5f == 320.0f);
            CHECK(cell.bLargeIcon);
            CHECK(cell.name == "Chalk");
        }
        else
        {
            CHECK_FALSE(cell.bSelected);
            CHECK(cell.rect.width == JONESITEMROWLAYOUT_CELL_SIZE);
            CHECK_FALSE(cell.bLargeIcon);
            const float centerX = cell.rect.x + cell.rect.width * 0.5f;
            if ( i < 2 )
            {
                CHECK(centerX < 320.0f);
            }
            else if ( i > 2 )
            {
                CHECK(centerX > 320.0f);
            }
        }
        CHECK(cell.bHasIconImage);
        CHECK(cell.iconAlpha == (cell.bBlocked ? 0.35f : 1.0f));
        CHECK(cell.countRect.x + cell.countRect.width <= cell.rect.x + cell.rect.width);
        CHECK(cell.countRect.y >= cell.rect.y + cell.rect.height * 0.5f);
    }
    CHECK(aCells[1].bBlocked);
    CHECK(aCells[1].iconAlpha == doctest::Approx(0.35f));
    CHECK(aCells[0].countText == "3");
    CHECK(aCells[2].countText.empty());
    CHECK(aCells[1].noUseText.empty());
    CHECK(aCells[2].name == "Chalk");

    ui::Rect highlight;
    bool bHasHighlight = false;
    REQUIRE(JonesItemRowWidget_DescribeHighlightForTest(640.0f, 1.0f, &highlight,
        &bHasHighlight));
    CHECK(bHasHighlight);
    CHECK(highlight.width == JONESITEMROWLAYOUT_SELECTED_SIZE);
    CHECK(highlight.x + highlight.width * 0.5f == 320.0f);
    CHECK(highlight.y == 240.0f - highlight.height * 0.5f);
}

TEST_CASE("the selected blocked item shows the game's no-use line below its name")
{
    RowTest test;
    ResetItems(3);
    g_startSelected = 1;
    g_items[1].bBlocked = true;
    test.SetIconIds();
    JonesUiTest_SetString("JONES_STR_INV_CHALK", "Chalk");
    JonesUiTest_SetString("JONES_STR_INV_NOUSE", "Cannot use");
    JonesItemRowMenu_Open();

    JonesItemRowCellForTest aCells[JONESITEMROW_MAX_ITEMS];
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 16u) == 3u);
    CHECK(aCells[1].bSelected);
    CHECK(aCells[1].bBlocked);
    CHECK(aCells[1].noUseText == "Cannot use");
}

TEST_CASE("the row fits 4:3 to 21:9 and ends fade out at the canvas edges")
{
    RowTest test;
    ResetItems(15);
    g_startSelected = 7;
    test.SetIconIds();
    JonesUiTest_SetString("JONES_STR_INV_CHALK", "Chalk");
    JonesItemRowMenu_Open();

    const float aWidths[] = { 640.0f, 480.0f * 16.0f / 9.0f, 480.0f * 21.0f / 9.0f };
    for ( float width : aWidths )
    {
        JonesItemRowCellForTest aCells[16];
        REQUIRE(JonesItemRowWidget_DescribeForTest(width, 1.0f, aCells, 16u) == 15u);

        const JonesItemRowCellForTest& selected = aCells[7];
        CHECK(std::fabs(selected.rect.x + selected.rect.width * 0.5f - width * 0.5f)
            < 1.0f);

        for ( int i = 0; i < 15; ++i )
        {
            if ( i > 0 )
            {
                CHECK(aCells[i].rect.x >= aCells[i - 1].rect.x + aCells[i - 1].rect.width
                    - 1.0e-4f);
            }
            const float center = aCells[i].rect.x + aCells[i].rect.width * 0.5f;
            if ( center < 0.0f || center > width )
            {
                CHECK(aCells[i].edgeAlpha == 0.0f);
            }
        }

        // The leftmost visible cell is dimmer than the centred selected cell.
        CHECK(aCells[0].edgeAlpha < 1.0f);
        CHECK(aCells[7].edgeAlpha == 1.0f);
    }
}

TEST_CASE("the edge fade is measured in canvas units at every pixel scale")
{
    RowTest test;
    ResetItems(9);
    g_startSelected = 4;
    test.SetIconIds();
    JonesUiTest_SetString("JONES_STR_INV_CHALK", "Chalk");
    JonesItemRowMenu_Open();

    const float aScales[] = { 1.0f, 1.5f, 2.0f, 3.0f };
    float firstAlpha = -1.0f;
    for ( float scale : aScales )
    {
        JonesItemRowCellForTest aCells[16];
        REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, scale, aCells, 16u) == 9u);
        const float alpha = aCells[0].edgeAlpha;
        CHECK(alpha > 0.0f);
        CHECK(alpha < 1.0f);
        if ( firstAlpha < 0.0f )
        {
            firstAlpha = alpha;
        }
        else
        {
            CHECK(alpha == doctest::Approx(firstAlpha).epsilon(1.0e-6));
        }
    }
}

TEST_CASE("the row slides under the bright frame and the cells are whole pixels at 720p to 1440p")
{
    RowTest test;
    ResetItems(5);
    g_startSelected = 1;
    test.SetIconIds();
    JonesItemRowMenu_Open();
    JonesHudWidgetFrame frame = test.Frame();
    test.PrepareUntilStable(frame);

    JonesItemRowCellForTest aCells[16];
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 16u) == 5u);
    CHECK(aCells[1].bSelected);
    CHECK(aCells[1].rect.width == JONESITEMROWLAYOUT_SELECTED_SIZE);

    // Moving right starts with the old selection's picture at rest: nothing jumps.
    g_input.wheelSteps = 1;
    test.StepMenu(1000u);
    g_input.wheelSteps = 0;
    REQUIRE(JonesItemRowMenu_GetRow()->selectedIndex == 2);
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 16u) == 5u);
    CHECK(aCells[1].rect.width == JONESITEMROWLAYOUT_SELECTED_SIZE);
    CHECK(aCells[1].rect.x + aCells[1].rect.width * 0.5f == 320.0f);
    CHECK_FALSE(aCells[1].bSelected);
    CHECK(aCells[2].bSelected);
    CHECK(aCells[2].rect.width == JONESITEMROWLAYOUT_CELL_SIZE);
    CHECK(aCells[2].rect.x + aCells[2].rect.width * 0.5f
        == doctest::Approx(320.0f + JONESITEMROWLAYOUT_NEIGHBOR_DISTANCE));

    // The bright frame stays fixed at the middle while the row slides.
    ui::Rect highlight;
    bool bHasHighlight = false;
    REQUIRE(JonesItemRowWidget_DescribeHighlightForTest(640.0f, 1.0f, &highlight,
        &bHasHighlight));
    CHECK(bHasHighlight);
    CHECK(highlight.x + highlight.width * 0.5f == 320.0f);
    CHECK(highlight.width == JONESITEMROWLAYOUT_SELECTED_SIZE);

    // Halfway through the slide the new selected item is closer and grows into the middle;
    // at 120 ms it rests there.
    test.StepMenu(1060u);
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 16u) == 5u);
    const float middle = aCells[2].rect.x + aCells[2].rect.width * 0.5f;
    CHECK(middle > 320.0f);
    CHECK(middle < 320.0f + JONESITEMROWLAYOUT_NEIGHBOR_DISTANCE);
    CHECK(aCells[2].rect.width > JONESITEMROWLAYOUT_CELL_SIZE);
    CHECK(aCells[2].rect.width < JONESITEMROWLAYOUT_SELECTED_SIZE);
    CHECK(aCells[2].bSelected);
    test.StepMenu(1120u);
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 16u) == 5u);
    CHECK(aCells[2].rect.x + aCells[2].rect.width * 0.5f == doctest::Approx(320.0f));
    CHECK(aCells[2].rect.width == JONESITEMROWLAYOUT_SELECTED_SIZE);
    CHECK(aCells[1].rect.width == JONESITEMROWLAYOUT_CELL_SIZE);

    const int aLines[] = { 720, 1080, 1440 };
    for ( int lines : aLines )
    {
        const float pixelScale = static_cast<float>(lines) / 480.0f;
        const float targetWidth = std::round(16.0f * static_cast<float>(lines) / 9.0f);
        const float canvasWidth = targetWidth / pixelScale;
        REQUIRE(JonesItemRowWidget_DescribeForTest(canvasWidth, pixelScale, aCells, 16u)
            == 5u);
        for ( int i = 0; i < 5; ++i )
        {
            const float values[] = {
                aCells[i].rect.x * pixelScale,
                aCells[i].rect.y * pixelScale,
                aCells[i].rect.width * pixelScale,
                aCells[i].rect.height * pixelScale,
                aCells[i].iconRect.x * pixelScale,
                aCells[i].iconRect.y * pixelScale,
                aCells[i].iconRect.width * pixelScale,
                aCells[i].iconRect.height * pixelScale,
            };
            for ( float value : values )
            {
                CHECK(std::fabs(value - std::round(value)) < 1.0e-3f);
            }
        }
    }
}

TEST_CASE("the picture is sized from the cell width at rest and during a slide")
{
    RowTest test;
    ResetItems(5);
    g_startSelected = 2;
    test.SetIconIds();
    JonesUiTest_SetString("JONES_STR_INV_CHALK", "Chalk");
    JonesItemRowMenu_Open();

    // At rest the picture keeps its exact pixel size for both cell sizes at each scale.
    const float aScales[] = { 1.0f, 1.5f, 3.0f };
    for ( float scale : aScales )
    {
        JonesItemRowCellForTest aCells[8];
        REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, scale, aCells, 8u) == 5u);
        const float normalPixels = std::round(
            JONESITEMROWLAYOUT_CELL_SIZE * 0.62f * scale);
        const float selectedPixels = std::round(
            JONESITEMROWLAYOUT_SELECTED_SIZE * 0.62f * scale);
        for ( int i = 0; i < 5; ++i )
        {
            const float expected = i == 2 ? selectedPixels : normalPixels;
            CHECK(std::fabs(aCells[i].iconRect.width * scale - expected) < 1.0e-3f);
            CHECK(std::fabs(aCells[i].iconRect.height * scale - expected) < 1.0e-3f);
            CHECK(std::fabs((aCells[i].iconRect.x + aCells[i].iconRect.width * 0.5f)
                - (aCells[i].rect.x + aCells[i].rect.width * 0.5f))
                <= 0.5f / scale + 1.0e-4f);
        }
    }

    // During a slide the new selected cell grows into the middle and its picture grows with it.
    g_input.wheelSteps = 1;
    test.StepMenu(1000u);
    g_input.wheelSteps = 0;
    REQUIRE(JonesItemRowMenu_GetRow()->selectedIndex == 3);
    JonesItemRowCellForTest aCells[8];
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 8u) == 5u);
    const float startWidth = aCells[3].rect.width;
    const float startIconWidth = aCells[3].iconRect.width;
    CHECK(startWidth == JONESITEMROWLAYOUT_CELL_SIZE);

    test.StepMenu(1030u);
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 8u) == 5u);
    const float earlyWidth = aCells[3].rect.width;
    const float earlyIconWidth = aCells[3].iconRect.width;
    CHECK(earlyIconWidth > startIconWidth);
    CHECK(std::fabs(earlyIconWidth - std::round(earlyWidth * 0.62f)) < 1.0e-3f);

    test.StepMenu(1090u);
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 8u) == 5u);
    const float lateWidth = aCells[3].rect.width;
    const float lateIconWidth = aCells[3].iconRect.width;
    CHECK(lateWidth > earlyWidth);
    CHECK(lateIconWidth > earlyIconWidth);
    CHECK(std::fabs(lateIconWidth - std::round(lateWidth * 0.62f)) < 1.0e-3f);

    test.StepMenu(1120u);
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 8u) == 5u);
    CHECK(aCells[3].rect.width == JONESITEMROWLAYOUT_SELECTED_SIZE);
    const float selectedPixels = std::round(
        JONESITEMROWLAYOUT_SELECTED_SIZE * 0.62f);
    CHECK(std::fabs(aCells[3].iconRect.width - selectedPixels) < 1.0e-3f);
}

TEST_CASE("the empty row draws one localized line and no cells")
{
    RowTest test;
    ResetItems(0);
    JonesItemRowMenu_Open();

    std::string text;
    ui::Rect rect;
    CHECK(JonesItemRowWidget_DescribeEmptyForTest(640.0f, 1.0f, &text, &rect));
    CHECK(text == "No items");
    CHECK(rect.width == 640.0f);
    JonesItemRowCellForTest aCells[1];
    CHECK(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 1u) == 0u);

    JonesUiText_SetLanguage(JonesUiLanguage::German);
    CHECK(JonesItemRowWidget_DescribeEmptyForTest(640.0f, 1.0f, &text, &rect));
    CHECK(text == "Keine Gegenst\xC3\xA4nde");
    JonesUiText_SetLanguage(JonesUiLanguage::English);
}

TEST_CASE("long German names wrap to two lines without overlap")
{
    ui::NullPainterDesc desc;
    desc.glyphWidth = 10.0f;
    desc.lineHeight = 19.0f;
    ui::NullPainter painter(desc);

    const JonesItemRowNameForTest name = JonesItemRowWidget_NameForTest(painter, 1u,
        "Infernalische Maschine Teile", 320.0f, 300.0f, 240.0f);
    REQUIRE(name.numLines == 2);
    CHECK(name.aLines[0].text == "Infernalische");
    CHECK(name.aLines[1].text == "Maschine Teile");
    CHECK(name.aLines[0].rect.y + name.aLines[0].rect.height
        <= name.aLines[1].rect.y + 1.0e-4f);
    CHECK(name.aLines[0].rect.width == 240.0f);
    CHECK(name.aLines[1].rect.width == 240.0f);
    CHECK_FALSE(name.bShrunk);

    const JonesItemRowNameForTest shortName = JonesItemRowWidget_NameForTest(painter, 1u,
        "Peitsche", 320.0f, 300.0f, 240.0f);
    CHECK(shortName.numLines == 1);
    CHECK(shortName.aLines[0].text == "Peitsche");
}

TEST_CASE("row images are made ahead and released on size and icon generation changes")
{
    RowTest test;
    ResetItems(4);
    test.SetIconIds();
    JonesUiTest_SetString("JONES_STR_INV_CHALK", "Chalk");
    JonesItemRowMenu_Open();

    JonesHudWidgetFrame frame = test.Frame(1.0f);
    test.PrepareUntilStable(frame);
    const std::size_t madeOnce = JonesItemRowWidget_ImagesMadeForTest();
    CHECK(madeOnce == 2u + 4u * 2u);
    CHECK(JonesItemRowWidget_ImagesReleasedForTest() == 0u);

    JonesItemRowWidget_Prepare(frame);
    CHECK(JonesItemRowWidget_ImagesMadeForTest() == madeOnce);
    CHECK(JonesItemRowWidget_ImagesReleasedForTest() == 0u);

    // A pixel-size change releases the frames and icons and makes them again at the new size.
    frame.pixelScale = 2.0f;
    JonesItemRowWidget_Prepare(frame);
    CHECK(JonesItemRowWidget_ImagesReleasedForTest() == madeOnce);
    test.PrepareUntilStable(frame);
    CHECK(JonesItemRowWidget_ImagesMadeForTest() == madeOnce * 2u);
    CHECK(JonesItemRowWidget_ImagesReleasedForTest() == madeOnce);

    // A new icon generation refreshes only the item pictures.
    ++g_iconStub.generation;
    JonesItemRowWidget_Prepare(frame);
    CHECK(JonesItemRowWidget_ImagesReleasedForTest() == madeOnce + 4u * 2u);
    test.PrepareUntilStable(frame);
    CHECK(JonesItemRowWidget_ImagesMadeForTest() == madeOnce * 2u + 4u * 2u);

    // pfReset forgets the ids; the host destroys the painter's images.
    const std::size_t releasedBeforeReset = JonesItemRowWidget_ImagesReleasedForTest();
    JonesItemRowWidget_Reset();
    CHECK(JonesItemRowWidget_ImagesReleasedForTest() == releasedBeforeReset);
}

TEST_CASE("the selected item's pictures are made first and its neighbours follow outwards")
{
    RowTest test;
    ResetItems(5);
    g_startSelected = 2;
    test.SetIconIds();
    JonesUiTest_SetString("JONES_STR_INV_CHALK", "Chalk");
    JonesItemRowMenu_Open();

    JonesHudWidgetFrame frame = test.Frame(1.0f);
    // First call makes the two frame pictures; the next two make the selected item's two kinds.
    JonesItemRowWidget_Prepare(frame);
    JonesItemRowWidget_Prepare(frame);
    JonesItemRowCellForTest aCells[16];
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 16u) == 5u);
    CHECK(aCells[2].bHasIconImage);
    CHECK_FALSE(aCells[1].bHasIconImage);
    CHECK_FALSE(aCells[3].bHasIconImage);

    // The immediate neighbour to the left is next, before the right one.
    JonesItemRowWidget_Prepare(frame);
    REQUIRE(JonesItemRowWidget_DescribeForTest(640.0f, 1.0f, aCells, 16u) == 5u);
    CHECK(aCells[1].bHasIconImage);
    CHECK_FALSE(aCells[3].bHasIconImage);
}

TEST_CASE("the paused background is taken once per opening and released on close and device change")
{
    RowTest test;
    ResetItems(2);
    test.SetIconIds();
    test.SetTestBackground();
    JonesUiTest_SetString("JONES_STR_INV_CHALK", "Chalk");
    JonesItemRowMenu_Open();

    CHECK(JonesItemRowBackdrop_GetMadeCountForTest() == 1u);
    CHECK(JonesItemRowBackdrop_GetPixels(nullptr, nullptr) != nullptr);

    JonesHudWidgetFrame frame = test.Frame();
    for ( int i = 0; i < 5; ++i )
    {
        JonesItemRowWidget_Prepare(frame);
    }
    CHECK(JonesItemRowWidget_BackgroundUploadsForTest() == 1u);
    CHECK(JonesItemRowWidget_HasBackgroundForTest());
    CHECK(JonesItemRowBackdrop_GetMadeCountForTest() == 1u);

    // Drawing one frame works and the row is in the overlay table last.
    JonesItemRowWidget_Draw(frame);
    const std::span<const JonesHudWidget> widgets = JonesHudOverlay_WidgetsForTest();
    REQUIRE(!widgets.empty());
    CHECK(widgets.back().pfDraw == &JonesItemRowWidget_Draw);

    test.CloseAndFinish();
    CHECK(JonesItemRowWidget_WantsDraw() == false);
    CHECK(JonesItemRowWidget_WantsPrepare());
    JonesItemRowWidget_Prepare(frame);
    CHECK_FALSE(JonesItemRowWidget_HasBackgroundForTest());
    CHECK(JonesItemRowWidget_BackgroundReleasesForTest() == 1u);
    CHECK(JonesItemRowBackdrop_GetReleasedCountForTest() == 1u);
    CHECK_FALSE(JonesItemRowWidget_WantsPrepare());

    // Opening again takes one new picture; a device change reset frees the captured pixels.
    const std::uint32_t releasedBefore = JonesItemRowBackdrop_GetReleasedCountForTest();
    ResetItems(2);
    test.SetTestBackground();
    JonesItemRowMenu_Open();
    CHECK(JonesItemRowBackdrop_GetMadeCountForTest() == 2u);
    JonesItemRowWidget_Prepare(frame);
    CHECK(JonesItemRowWidget_BackgroundUploadsForTest() == 2u);
    JonesItemRowWidget_Reset();
    CHECK(JonesItemRowBackdrop_GetReleasedCountForTest() == releasedBefore + 1u);
    CHECK_FALSE(JonesItemRowWidget_HasBackgroundForTest());
}

TEST_CASE("an unreadable picture only darkens")
{
    RowTest test;
    ResetItems(2);
    test.SetIconIds();
    JonesItemRowBackdrop_SetTestPixelsForTest(nullptr, 0u, 0u);
    JonesItemRowMenu_Open();

    CHECK(JonesItemRowBackdrop_GetMadeCountForTest() == 0u);
    JonesHudWidgetFrame frame = test.Frame();
    JonesItemRowWidget_Prepare(frame);
    CHECK(JonesItemRowWidget_BackgroundUploadsForTest() == 0u);
    CHECK_FALSE(JonesItemRowWidget_HasBackgroundForTest());
    CHECK(JonesItemRowWidget_WantsDraw());

    JonesItemRowWidget_Draw(frame);
}
