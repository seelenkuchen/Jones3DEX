// Added: the new inventory row's header, hint line, option row and text tests.
#include "JonesItemRowWidgetTestSupport.h"

#include <string>

using namespace ItemRowWidgetTest;

namespace
{
    struct HeaderFontCounter
    {
        int calls = 0;
        int lastHeight = 0;
        ui::FontId font = 1;
    };

    ui::FontId CountingHeaderFont(void* pUser, int canvasHeight)
    {
        HeaderFontCounter* pCounter = static_cast<HeaderFontCounter*>(pUser);
        ++pCounter->calls;
        pCounter->lastHeight = canvasHeight;
        return pCounter->font;
    }
}

TEST_CASE("the treasure panel sits bottom right with the game treasure label and two lines")
{
    RowTest test;
    ResetItems(1);
    g_header.money = 123;
    g_header.numFoundTreasures = 7;
    JonesUiTest_SetString("JONES_STR_INV_TREASURE", "Treasure");

    FixedFontPainter fixedPainter;
    JonesItemRowHeader header{};
    header.money = 123;
    header.numFoundTreasures = 7;
    JonesItemRowTreasureForTest panel;
    REQUIRE(JonesItemRowTreasureView_DescribeForTest(fixedPainter, 1u, &header, 640.0f,
        1.0f, true, &panel));
    CHECK(panel.treasureText == "Treasure 7");
    CHECK(panel.moneyText == "$123");
    CHECK(panel.bHasChest);

    // Right edge 14 from the canvas, vertical centre 426, padding 8 by 6.
    CHECK(panel.panelRect.x + panel.panelRect.width == doctest::Approx(626.0f));
    CHECK(panel.panelRect.y + panel.panelRect.height * 0.5f == doctest::Approx(426.0f));
    CHECK(panel.panelRect.x + 8.0f == doctest::Approx(panel.chestRect.x));
    CHECK(panel.chestRect.width == 32.0f);
    CHECK(panel.chestRect.height == 32.0f);
    CHECK(panel.chestRect.y + panel.chestRect.height * 0.5f
        == doctest::Approx(426.0f));
    CHECK(panel.treasureRect.x == doctest::Approx(panel.chestRect.x + 32.0f + 8.0f));
    CHECK(panel.moneyRect.x == doctest::Approx(panel.treasureRect.x));
    CHECK(panel.treasureRect.y == doctest::Approx(panel.panelRect.y + 6.0f));
    CHECK(panel.treasureRect.height == 13.0f);
    CHECK(panel.moneyRect.height == 13.0f);
    CHECK(panel.moneyRect.y == doctest::Approx(
        panel.treasureRect.y + panel.treasureRect.height + 2.0f));
    CHECK(panel.panelRect.y + panel.panelRect.height
        == doctest::Approx(panel.moneyRect.y + panel.moneyRect.height + 6.0f));

    // The panel loads the 13-unit text size for both lines.
    JonesHudWidgetFrame frame = test.Frame();
    HeaderFontCounter counter;
    frame.pfLoadFont = &CountingHeaderFont;
    frame.pFontUser = &counter;
    JonesItemRowTreasureView_Prepare(frame);
    CHECK(counter.calls == 1);
    CHECK(counter.lastHeight == 13);

    // The German label is translated through the game string, and zero values stay readable.
    JonesUiTest_SetString("JONES_STR_INV_TREASURE", "Schatz");
    REQUIRE(JonesItemRowTreasureView_DescribeForTest(fixedPainter, 1u, &header, 640.0f,
        1.0f, true, &panel));
    CHECK(panel.treasureText == "Schatz 7");
    JonesItemRowHeader zero{};
    REQUIRE(JonesItemRowTreasureView_DescribeForTest(fixedPainter, 1u, &zero, 640.0f,
        1.0f, true, &panel));
    CHECK(panel.treasureText == "Schatz 0");
    CHECK(panel.moneyText == "$0");
}

TEST_CASE("the text-only treasure panel keeps the same size")
{
    RowTest test;
    ResetItems(1);
    JonesUiTest_SetString("JONES_STR_INV_TREASURE", "Treasure");

    FixedFontPainter painter;
    JonesItemRowHeader header{};
    header.money = 123;
    header.numFoundTreasures = 7;
    JonesItemRowTreasureForTest withChest;
    JonesItemRowTreasureForTest textOnly;
    REQUIRE(JonesItemRowTreasureView_DescribeForTest(painter, 1u, &header, 640.0f, 1.0f,
        true, &withChest));
    REQUIRE(JonesItemRowTreasureView_DescribeForTest(painter, 1u, &header, 640.0f, 1.0f,
        false, &textOnly));
    CHECK(withChest.bHasChest);
    CHECK_FALSE(textOnly.bHasChest);
    CHECK(textOnly.panelRect.x == withChest.panelRect.x);
    CHECK(textOnly.panelRect.y == withChest.panelRect.y);
    CHECK(textOnly.panelRect.width == withChest.panelRect.width);
    CHECK(textOnly.panelRect.height == withChest.panelRect.height);
    CHECK(textOnly.chestRect.x == withChest.chestRect.x);
    CHECK(textOnly.chestRect.y == withChest.chestRect.y);
    CHECK(textOnly.treasureRect.x == withChest.treasureRect.x);
    CHECK(textOnly.moneyRect.x == withChest.moneyRect.x);
    CHECK(textOnly.treasureText == withChest.treasureText);
    CHECK(textOnly.moneyText == withChest.moneyText);
}

TEST_CASE("the treasure panel never overlaps the hint line at 640 and 853 in English and German")
{
    RowTest test;
    ResetItems(1);
    g_startSelected = 0;
    g_items[0].menuId = JONESHUD_MENU_INVITEM_ZIPPO;
    g_items[0].inventoryId = SITHWEAPON_ZIPPO;
    g_items[0].bInHand = true;
    g_header.money = 1234567;
    g_header.numFoundTreasures = 99;
    JonesItemRowMenu_Open();
    ui::NullPainterDesc desc;
    desc.glyphWidth = 7.0f;
    desc.lineHeight = 16.0f;
    ui::NullPainter painter(desc);

    const float aWidths[] = { 640.0f, 853.0f };
    for ( int language = 0; language < 2; ++language )
    {
        JonesUiText_SetLanguage(language == 0 ? JonesUiLanguage::English
            : JonesUiLanguage::German);
        JonesUiTest_SetString("JONES_STR_INV_TREASURE",
            language == 0 ? "Treasures" : "Sch\xC3\xA4tze");
        for ( float width : aWidths )
        {
            const JonesItemRowHintForTest hint = JonesItemRowHint_DescribeForTest(
                painter, 1u, width, false);
            JonesItemRowTreasureForTest panel;
            REQUIRE(JonesItemRowTreasureView_DescribeForTest(painter, 1u, &g_header, width,
                1.0f, true, &panel));
            CHECK(hint.bShown);
            CHECK(panel.panelRect.x + panel.panelRect.width
                == doctest::Approx(width - 14.0f));
            CHECK(panel.panelRect.y + panel.panelRect.height * 0.5f
                == doctest::Approx(426.0f));

            const ui::Rect& a = panel.panelRect;
            const ui::Rect& b = hint.backdrop;
            const bool bOverlap = a.x < b.x + b.width && b.x < a.x + a.width
                && a.y < b.y + b.height && b.y < a.y + a.height;
            CHECK_FALSE(bOverlap);
        }
    }
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    JonesUiTest_SetString(nullptr, nullptr);
}

TEST_CASE("the hint uses 450 at 853 and drops only when measured against the treasure panel")
{
    RowTest test;
    ResetItems(2);
    g_startSelected = 0;
    g_items[0].menuId = JONESHUD_MENU_INVITEM_ZIPPO;
    g_items[0].inventoryId = SITHWEAPON_ZIPPO;
    g_items[0].bInHand = true;
    g_items[1].menuId = JONESHUD_MENU_INVITEM_CHALK;
    g_items[1].bInHand = false;
    g_header.money = 1234567;
    g_header.numFoundTreasures = 99;
    ui::NullPainterDesc desc;
    desc.glyphWidth = 7.0f;
    desc.lineHeight = 16.0f;
    ui::NullPainter painter(desc);

    for ( int language = 0; language < 2; ++language )
    {
        JonesUiText_SetLanguage(language == 0 ? JonesUiLanguage::English
            : JonesUiLanguage::German);
        JonesUiTest_SetString("JONES_STR_INV_TREASURE",
            language == 0 ? "Treasures" : "Sch\xC3\xA4tze");

        g_items[0].bInHand = true;
        JonesItemRowMenu_Reset();
        JonesItemRowMenu_Open();
        const JonesItemRowHintForTest putAway853 = JonesItemRowHint_DescribeForTest(
            painter, 1u, 853.0f, false);
        CHECK(putAway853.aParts[1].text == (language == 0 ? "Put away" : "Wegstecken"));
        CHECK(putAway853.backdrop.y + putAway853.backdrop.height * 0.5f
            == doctest::Approx(450.0f));

        g_items[0].bInHand = false;
        JonesItemRowMenu_Reset();
        JonesItemRowMenu_Open();
        const JonesItemRowHintForTest use853 = JonesItemRowHint_DescribeForTest(
            painter, 1u, 853.0f, false);
        CHECK(use853.aParts[1].text == (language == 0 ? "Use" : "Benutzen"));
        CHECK(use853.backdrop.y == doctest::Approx(putAway853.backdrop.y));
        CHECK(use853.backdrop.x == doctest::Approx(putAway853.backdrop.x));
        CHECK(use853.backdrop.width == doctest::Approx(putAway853.backdrop.width));

        ui::Rect first640;
        for ( int inHand = 0; inHand < 2; ++inHand )
        {
            g_items[0].bInHand = inHand != 0;
            JonesItemRowMenu_Reset();
            JonesItemRowMenu_Open();
            const JonesItemRowHintForTest hint = JonesItemRowHint_DescribeForTest(
                painter, 1u, 640.0f, false);
            JonesItemRowTreasureForTest panel;
            REQUIRE(JonesItemRowTreasureView_DescribeForTest(painter, 1u, &g_header, 640.0f,
                1.0f, true, &panel));
            const ui::Rect& a = panel.panelRect;
            const ui::Rect& b = hint.backdrop;
            const bool bOverlap = a.x < b.x + b.width && b.x < a.x + a.width
                && a.y < b.y + b.height && b.y < a.y + a.height;
            CHECK_FALSE(bOverlap);
            if ( inHand == 0 )
            {
                first640 = hint.backdrop;
            }
            else
            {
                CHECK(hint.backdrop.x == doctest::Approx(first640.x));
                CHECK(hint.backdrop.y == doctest::Approx(first640.y));
                CHECK(hint.backdrop.width == doctest::Approx(first640.width));
            }
            CHECK(putAway853.backdrop.y == doctest::Approx(440.0f));
        }
    }
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    JonesUiTest_SetString(nullptr, nullptr);
}

TEST_CASE("the hint drops below the treasure panel only when its measured line meets it")
{
    ui::NullPainterDesc desc;
    desc.glyphWidth = 9.0f;
    desc.lineHeight = 16.0f;
    ui::NullPainter painter(desc);

    RowTest test;
    ResetItems(1);
    g_startSelected = 0;
    g_items[0].menuId = JONESHUD_MENU_INVITEM_ZIPPO;
    g_items[0].inventoryId = SITHWEAPON_ZIPPO;
    g_items[0].bInHand = true;
    g_header.money = 1234567;
    g_header.numFoundTreasures = 99;

    for ( int language = 0; language < 2; ++language )
    {
        JonesUiText_SetLanguage(language == 0 ? JonesUiLanguage::English
            : JonesUiLanguage::German);
        JonesUiTest_SetString("JONES_STR_INV_TREASURE",
            language == 0 ? "Treasures" : "Sch\xC3\xA4tze");
        JonesItemRowMenu_Reset();
        JonesItemRowMenu_Open();
        const JonesItemRowHintForTest putAway = JonesItemRowHint_DescribeForTest(
            painter, 1u, 640.0f, false);
        JonesItemRowTreasureForTest panel;
        REQUIRE(JonesItemRowTreasureView_DescribeForTest(painter, 1u, &g_header, 640.0f,
            1.0f, true, &panel));
        CHECK(panel.panelRect.x < putAway.backdrop.x + putAway.backdrop.width);
        CHECK(putAway.backdrop.x < panel.panelRect.x + panel.panelRect.width);
        CHECK(putAway.backdrop.y + putAway.backdrop.height * 0.5f
            == doctest::Approx(458.0f));
        const ui::Rect& a = panel.panelRect;
        const ui::Rect& b = putAway.backdrop;
        const bool bOverlap = a.x < b.x + b.width && b.x < a.x + a.width
            && a.y < b.y + b.height && b.y < a.y + a.height;
        CHECK_FALSE(bOverlap);

        g_items[0].bInHand = false;
        JonesItemRowMenu_Reset();
        JonesItemRowMenu_Open();
        const JonesItemRowHintForTest use = JonesItemRowHint_DescribeForTest(
            painter, 1u, 640.0f, false);
        CHECK(use.backdrop.x == doctest::Approx(putAway.backdrop.x));
        CHECK(use.backdrop.y == doctest::Approx(putAway.backdrop.y));
        CHECK(use.backdrop.width == doctest::Approx(putAway.backdrop.width));
        g_items[0].bInHand = true;
    }
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    JonesUiTest_SetString(nullptr, nullptr);
}

TEST_CASE("the hint line uses the last device's keyboard or pad icon set")
{
    RowTest test;
    ResetItems(1);
    JonesItemRowMenu_Open();
    JonesHudWidgetFrame frame = test.Frame();
    frame.pfLoadIcon = &LoadPathIcon;

    IconPathLoad load;
    frame.pIconUser = &load;
    JonesItemRowHint_Prepare(frame);

    FixedFontPainter fixedPainter;
    const JonesItemRowHintForTest keyboardHint = JonesItemRowHint_DescribeForTest(
        fixedPainter, 1u, 640.0f, false);
    CHECK(keyboardHint.bShown);
    CHECK_FALSE(keyboardHint.bPad);
    CHECK(keyboardHint.aParts[0].text == "Move");
    CHECK(keyboardHint.aParts[1].text == "Use");
    CHECK(keyboardHint.aParts[2].text == "Close");
    CHECK(keyboardHint.aParts[0].aIconPaths[0]
        == "prompts/keyboard/Arrow_Left_Key_Dark.png");
    CHECK(keyboardHint.aParts[0].aIconPaths[1]
        == "prompts/keyboard/Arrow_Right_Key_Dark.png");
    CHECK(keyboardHint.aParts[1].aIconPaths[0] == "prompts/keyboard/Enter_Key_Dark.png");
    CHECK(keyboardHint.aParts[2].aIconPaths[0] == "prompts/keyboard/Esc_Key_Dark.png");
    CHECK(keyboardHint.backdrop.y + keyboardHint.backdrop.height <= 480.0f);

    // A PlayStation pad becomes the last device; its set is loaded for the gamepad controls.
    input::InputState& input = stdBabylonEvents_InputState();
    input.apply(platform::GamepadConnected{ 1u, platform::GamepadType::PlayStation });
    input.apply(platform::GamepadButtonChanged{ 1u, platform::GamepadButton::South, true });
    input.apply(platform::GamepadButtonChanged{ 1u, platform::GamepadButton::South, false });

    load.paths.clear();
    JonesItemRowHint_Prepare(frame);
    const JonesItemRowHintForTest padHint = JonesItemRowHint_DescribeForTest(
        fixedPainter, 1u, 640.0f, true);
    CHECK(padHint.bPad);
    CHECK(padHint.aParts[0].aIconPaths[0].rfind("prompts/ps5/", 0) == 0);
    CHECK(padHint.aParts[1].aIconPaths[0].rfind("prompts/ps5/", 0) == 0);
    CHECK(padHint.aParts[2].aIconPaths[0].rfind("prompts/ps5/", 0) == 0);
    CHECK(load.paths.size() == 4u);
}

TEST_CASE("the hint says Put away for the selected item in hand in both languages")
{
    FixedFontPainter painter;

    {
        RowTest test;
        ResetItems(2);
        g_startSelected = 0;
        g_items[0].menuId = JONESHUD_MENU_INVITEM_ZIPPO;
        g_items[0].inventoryId = SITHWEAPON_ZIPPO;
        g_items[0].bInHand = true;
        g_items[1].menuId = JONESHUD_MENU_INVITEM_CHALK;
        g_items[1].bInHand = false;
        JonesItemRowMenu_Open();

        JonesUiText_SetLanguage(JonesUiLanguage::English);
        JonesItemRowHintForTest hint = JonesItemRowHint_DescribeForTest(painter, 1u,
            640.0f, false);
        CHECK(hint.aParts[1].text == "Put away");
        JonesUiText_SetLanguage(JonesUiLanguage::German);
        hint = JonesItemRowHint_DescribeForTest(painter, 1u, 640.0f, false);
        CHECK(hint.aParts[1].text == "Wegstecken");
        JonesUiText_SetLanguage(JonesUiLanguage::English);
    }

    {
        RowTest test;
        ResetItems(2);
        g_startSelected = 0;
        g_items[0].menuId = JONESHUD_MENU_INVITEM_ZIPPO;
        g_items[0].bInHand = false;
        g_items[1].menuId = JONESHUD_MENU_INVITEM_CHALK;
        g_items[1].bInHand = false;
        JonesItemRowMenu_Open();

        JonesUiText_SetLanguage(JonesUiLanguage::English);
        JonesItemRowHintForTest hint = JonesItemRowHint_DescribeForTest(painter, 1u,
            640.0f, false);
        CHECK(hint.aParts[1].text == "Use");
        JonesUiText_SetLanguage(JonesUiLanguage::German);
        hint = JonesItemRowHint_DescribeForTest(painter, 1u, 640.0f, false);
        CHECK(hint.aParts[1].text == "Benutzen");
        JonesUiText_SetLanguage(JonesUiLanguage::English);
    }

    {
        RowTest test;
        ResetItems(2);
        g_startSelected = 1;
        g_items[0].menuId = JONESHUD_MENU_INVITEM_ZIPPO;
        g_items[0].bInHand = true;
        g_items[1].menuId = JONESHUD_MENU_INVITEM_CHALK;
        g_items[1].bInHand = false;
        JonesItemRowMenu_Open();

        JonesUiText_SetLanguage(JonesUiLanguage::English);
        JonesItemRowHintForTest hint = JonesItemRowHint_DescribeForTest(painter, 1u,
            640.0f, false);
        CHECK(hint.aParts[1].text == "Use");
        JonesUiText_SetLanguage(JonesUiLanguage::German);
        hint = JonesItemRowHint_DescribeForTest(painter, 1u, 640.0f, false);
        CHECK(hint.aParts[1].text == "Benutzen");
        JonesUiText_SetLanguage(JonesUiLanguage::English);
    }
}

TEST_CASE("the hint line with Put away fits at 640 and clears the treasure panel")
{
    ui::NullPainterDesc desc;
    desc.glyphWidth = 7.0f;
    desc.lineHeight = 16.0f;
    ui::NullPainter painter(desc);
    for ( int language = 0; language < 2; ++language )
    {
        RowTest test;
        ResetItems(1);
        g_startSelected = 0;
        g_items[0].menuId = JONESHUD_MENU_INVITEM_ZIPPO;
        g_items[0].inventoryId = SITHWEAPON_ZIPPO;
        g_items[0].bInHand = true;
        g_header.money = 1234567;
        g_header.numFoundTreasures = 99;
        JonesUiText_SetLanguage(language == 0 ? JonesUiLanguage::English
            : JonesUiLanguage::German);
        JonesUiTest_SetString("JONES_STR_INV_TREASURE",
            language == 0 ? "Treasures" : "Sch\xC3\xA4tze");
        JonesItemRowMenu_Open();

        const JonesItemRowHintForTest hint = JonesItemRowHint_DescribeForTest(painter, 1u,
            640.0f, false);
        CHECK(hint.aParts[1].text == (language == 0 ? "Put away" : "Wegstecken"));
        CHECK(hint.backdrop.x >= 0.0f);
        CHECK(hint.backdrop.x + hint.backdrop.width <= 640.0f);

        JonesItemRowTreasureForTest panel;
        REQUIRE(JonesItemRowTreasureView_DescribeForTest(painter, 1u, &g_header, 640.0f,
            1.0f, true, &panel));
        const ui::Rect& a = panel.panelRect;
        const ui::Rect& b = hint.backdrop;
        const bool bOverlap = a.x < b.x + b.width && b.x < a.x + a.width
            && a.y < b.y + b.height && b.y < a.y + a.height;
        CHECK_FALSE(bOverlap);
    }
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    JonesUiTest_SetString(nullptr, nullptr);
}

TEST_CASE("the New inventory Gameplay row reads, writes, is greyed out and reloads")
{
    SettingsTestContext testContext;
    ConfigTest config;

    const bool bDefaultOn = J3D_QOL_VALUE(true, false);
    CHECK_FALSE(stdConfig_Contains(JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY));
    JonesNewInventory_LoadConfig();
    CHECK(JonesNewInventory_IsEnabled() == bDefaultOn);
    CHECK_FALSE(stdConfig_Contains(JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY));

    REQUIRE(stdConfig_SetBool(JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY, false));
    JonesNewInventory_LoadConfig();
    CHECK_FALSE(JonesNewInventory_IsEnabled());
    REQUIRE(stdConfig_SetBool(JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY, true));
    JonesNewInventory_LoadConfig();
    CHECK(JonesNewInventory_IsEnabled() == bDefaultOn);

    JonesWeaponWheelGame_LoadConfig();
    JonesWeaponWheelGame_SetEnabled(true);
    JonesNewInventory_LoadConfig();
    JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
    CHECK(values.bNewInventory == bDefaultOn);

    JonesUiGameplayLayout layout;
    babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(true, values, layout);
    REQUIRE(layout.newInventory < screen.widgets.size());
    const babylon::ui::Toggle* pRow =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.newInventory]);
    REQUIRE(pRow != nullptr);
    CHECK(pRow->text == "New inventory");
    CHECK(pRow->enabled == J3D_QOL_VALUE(true, false));
    CHECK(pRow->value == bDefaultOn);
    CHECK(layout.newInventory > layout.weaponWheelSlowMotion);

    // German row text.
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    screen = JonesUiGameplay_BuildScreen(true, values, layout);
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    const babylon::ui::Toggle* pGerman =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.newInventory]);
    REQUIRE(pGerman != nullptr);
    CHECK(pGerman->text == "Neues Inventar");

    // With the weapon wheel off the row is shown but greyed out.
    JonesUiGameplayValues wheelOff = values;
    wheelOff.bWeaponWheel = false;
    screen = JonesUiGameplay_BuildScreen(true, wheelOff, layout);
    const babylon::ui::Toggle* pWheelOff =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.newInventory]);
    REQUIRE(pWheelOff != nullptr);
    CHECK_FALSE(pWheelOff->enabled);

    // Retail reports off and greys it out too.
    const JonesUiGameplayValues retailValues = JonesUiGameplay_LoadValues(false);
    CHECK_FALSE(retailValues.bNewInventory);
    JonesUiGameplayLayout retailLayout;
    screen = JonesUiGameplay_BuildScreen(false, retailValues, retailLayout);
    const babylon::ui::Toggle* pRetail =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[retailLayout.newInventory]);
    REQUIRE(pRetail != nullptr);
    CHECK_FALSE(pRetail->enabled);
    CHECK_FALSE(pRetail->value);

    // Applying writes and changes the setting at once; reloading keeps it.
    JonesUiGameplayValues changed = values;
    changed.bNewInventory = !values.bNewInventory;
    const bool bStoredBefore = stdConfig_GetBool(
        JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY, bDefaultOn);
    static_cast<void>(JonesUiGameplay_Apply(changed, true));
    CHECK(JonesNewInventory_IsEnabled() == (bDefaultOn && changed.bNewInventory));
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK(stdConfig_GetBool(JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY,
        bDefaultOn) == changed.bNewInventory);
#else
    CHECK(stdConfig_GetBool(JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY,
        bStoredBefore) == bStoredBefore);
#endif
    JonesNewInventory_LoadConfig();
    CHECK(JonesNewInventory_IsEnabled() == (bDefaultOn && changed.bNewInventory));

    // Retail turns it off in QOL builds and leaves the stored key alone in non-QOL builds.
    static_cast<void>(JonesUiGameplay_Apply(values, false));
    CHECK_FALSE(JonesNewInventory_IsEnabled());
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK_FALSE(stdConfig_GetBool(JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY, true));
#else
    CHECK(stdConfig_GetBool(JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY,
        bStoredBefore) == bStoredBefore);
#endif

    // The row help text is translated too.
    babylon::ui::Screen helpScreen = JonesUiGameplay_BuildScreen(true, values, layout);
    JonesUiOptionsHelp_Gameplay(helpScreen, layout);
    REQUIRE(layout.newInventory < helpScreen.help.size());
    CHECK(!helpScreen.help[layout.newInventory].empty());
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    helpScreen = JonesUiGameplay_BuildScreen(true, values, layout);
    JonesUiOptionsHelp_Gameplay(helpScreen, layout);
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    CHECK(helpScreen.help[layout.newInventory].find("Gegenst") != std::string::npos);
}

TEST_CASE("every new inventory text has a German entry")
{
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    const char* aKeys[] = {
        "New inventory",
        "No items",
        "Close",
        "Treasure",
        "Put away",
        "Show carried items in one fast row instead of the original inventory menu. Needs "
            "the weapon wheel and Modern controls.",
    };
    for ( const char* pKey : aKeys )
    {
        const std::string german = JonesUiText_Get(pKey);
        CHECK_MESSAGE(german != pKey, pKey);
        CHECK(!german.empty());
    }
    CHECK(std::string(JonesUiText_Get("New inventory")) == "Neues Inventar");
    CHECK(std::string(JonesUiText_Get("No items")) == "Keine Gegenst\xC3\xA4nde");
    CHECK(std::string(JonesUiText_Get("Close")) == "Schlie\xC3\x9F" "en");
    CHECK(std::string(JonesUiText_Get("Treasure")) == "Schatz");
    JonesUiText_SetLanguage(JonesUiLanguage::English);
}
