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

TEST_CASE("the header uses the game treasure string when it fits and the wheel health colours")
{
    RowTest test;
    ResetItems(1);
    g_header.money = 123;
    g_header.numFoundTreasures = 7;
    g_header.health = 50.0f;
    g_header.maxHealth = 100.0f;
    JonesUiTest_SetString("JONES_STR_INV_TREASURE", "Treasure");
    JonesItemRowMenu_Open();

    FixedFontPainter fixedPainter;
    JonesItemRowHeaderForTest header;
    REQUIRE(JonesItemRowHeaderView_DescribeForTest(fixedPainter, 1u,
        JonesItemRowMenu_GetHeader(), 640.0f, 1.0f, &header));
    CHECK(header.moneyText == "$123");
    CHECK(header.treasureText == "Treasure 7");
    CHECK(header.bTreasureLabelShown);
    CHECK(header.moneyRect.x == 14.0f);
    CHECK(header.treasureRect.x > header.moneyRect.x);
    CHECK(header.healthRect.x > 320.0f);
    CHECK(header.healthRect.y == 10.0f);
    CHECK(header.healthRect.height == 14.0f);
    CHECK(header.healthRect.x + header.healthRect.width <= 640.0f);
    CHECK(header.healthRatio == doctest::Approx(0.5f));
    CHECK(header.healthFillRect.width == doctest::Approx(header.healthRect.width * 0.5f));

    // The texts are vertically centred on the health bar's line.
    const float healthCenter = header.healthRect.y + header.healthRect.height * 0.5f;
    CHECK(header.moneyRect.y + header.moneyRect.height * 0.5f
        == doctest::Approx(healthCenter));
    CHECK(header.treasureRect.y + header.treasureRect.height * 0.5f
        == doctest::Approx(healthCenter));

    // The header view prepares the wheel's name font size (28, near count 21 times 1.3).
    JonesHudWidgetFrame frame = test.Frame();
    HeaderFontCounter counter;
    frame.pfLoadFont = &CountingHeaderFont;
    frame.pFontUser = &counter;
    JonesItemRowHeaderView_Prepare(frame);
    CHECK(counter.calls == 1);
    CHECK(counter.lastHeight == 28);

    // At 4:3 a five digit amount and the German label stay left of the health bar.
    JonesItemRowHeader bigHeader{};
    bigHeader.money = 12345;
    bigHeader.numFoundTreasures = 12;
    bigHeader.health = 50.0f;
    bigHeader.maxHealth = 100.0f;
    JonesUiTest_SetString("JONES_STR_INV_TREASURE", "Schatz");
    REQUIRE(JonesItemRowHeaderView_DescribeForTest(fixedPainter, 1u, &bigHeader, 640.0f,
        1.0f, &header));
    CHECK(header.moneyText == "$12345");
    CHECK(header.treasureText == "Schatz 12");
    CHECK(header.bTreasureLabelShown);
    CHECK(header.treasureRect.x + header.treasureRect.width < header.healthRect.x);

    // With wider text the label no longer fits and only the count stays.
    JonesUiTest_SetString("JONES_STR_INV_TREASURE", "Treasure");
    ui::NullPainterDesc desc;
    desc.glyphWidth = 40.0f;
    desc.lineHeight = 16.0f;
    ui::NullPainter widePainter(desc);
    REQUIRE(JonesItemRowHeaderView_DescribeForTest(widePainter, 1u,
        JonesItemRowMenu_GetHeader(), 640.0f, 1.0f, &header));
    CHECK_FALSE(header.bTreasureLabelShown);
    CHECK(header.treasureText == "7");
    CHECK(header.treasureRect.x + header.treasureRect.width < header.healthRect.x);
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
