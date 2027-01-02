// Added: the config keys, Gameplay rows and Options help of Auto-grab ladders and Keep pushing
// blocks.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <sith/Gameplay/sithLadderGrab.h>
#include <sith/Gameplay/sithPushChain.h>

#include <cstddef>
#include <string>

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

#if defined J3D_QOL_IMPROVEMENTS && !defined J3D_SPEEDRUN_BUILD
    constexpr bool kAutoMovesSupported = true;
#else
    constexpr bool kAutoMovesSupported = false;
#endif

    // One of the two options. Every test below runs for both, and checks that the other one
    // doesn't move with it.
    struct AutoMoveOption
    {
        const char* pKey;
        void (*pfLoadConfig)(void);
        int (*pfIsEnabled)(void);
        void (J3DAPI* pfSetEnabled)(int);
        bool JonesUiGameplayValues::*pValue;
        std::size_t JonesUiGameplayLayout::*pRow;
        const char* pLabel;
        const char* pGermanLabel;
        const char* pHelp;
        const char* pGermanHelp;
    };

    const AutoMoveOption g_aOptions[] =
    {
        { SITHLADDERGRAB_CFG_GAMEPLAY_AUTOGRABLADDERS, sithLadderGrab_LoadConfig,
            sithLadderGrab_IsEnabled, sithLadderGrab_SetEnabled,
            &JonesUiGameplayValues::bAutoGrabLadders, &JonesUiGameplayLayout::autoGrabLadders,
            "Auto-grab ladders", "Leitern automatisch greifen",
            "Indy grabs ladders by himself when he walks straight into them.",
            "Indy greift Leitern von selbst, wenn er gerade auf sie zul\xC3\xA4uft." },
        { SITHPUSHCHAIN_CFG_GAMEPLAY_KEEPPUSHING, sithPushChain_LoadConfig,
            sithPushChain_IsEnabled, sithPushChain_SetEnabled,
            &JonesUiGameplayValues::bKeepPushing, &JonesUiGameplayLayout::keepPushing,
            "Keep pushing blocks", "Bl\xC3\xB6" "cke weiterschieben",
            "Keep holding to push or pull again without a pause.",
            "Gedr\xC3\xBC" "ckt halten, um ohne Pause weiterzuschieben oder weiterzuziehen." },
    };

    const AutoMoveOption& OtherOption(const AutoMoveOption& option)
    {
        return &option == &g_aOptions[0] ? g_aOptions[1] : g_aOptions[0];
    }

    const babylon::ui::Toggle& GetRow(const babylon::ui::Screen& screen, std::size_t row)
    {
        REQUIRE(row < screen.widgets.size());
        const babylon::ui::Toggle* pToggle = std::get_if<babylon::ui::Toggle>(&screen.widgets[row]);
        REQUIRE(pToggle != nullptr);
        return *pToggle;
    }

    void LoadBothOptions()
    {
        for ( const AutoMoveOption& option : g_aOptions )
        {
            option.pfLoadConfig();
        }
    }
}

TEST_CASE("the automatic moves read their config keys without writing them until changed")
{
    SettingsTestContext testContext;
    ConfigTest config;

    CHECK(std::string(SITHLADDERGRAB_CFG_GAMEPLAY_AUTOGRABLADDERS) == "gameplay.autoGrabLadders");
    CHECK(std::string(SITHPUSHCHAIN_CFG_GAMEPLAY_KEEPPUSHING) == "gameplay.keepPushing");

    LoadBothOptions();
    for ( const AutoMoveOption& option : g_aOptions )
    {
        CAPTURE(option.pKey);
        const AutoMoveOption& other = OtherOption(option);

        CHECK((option.pfIsEnabled() != 0) == kAutoMovesSupported);
        CHECK_FALSE(stdConfig_Contains(option.pKey));

        // Accepting the unchanged value writes nothing.
        option.pfSetEnabled(kAutoMovesSupported ? 1 : 0);
        CHECK_FALSE(stdConfig_Contains(option.pKey));

        REQUIRE(stdConfig_SetBool(option.pKey, false));
        option.pfLoadConfig();
        CHECK_FALSE(option.pfIsEnabled());
        CHECK((other.pfIsEnabled() != 0) == kAutoMovesSupported);

        // Turning it on writes the key in a supported build; the others stay off.
        option.pfSetEnabled(1);
        CHECK((option.pfIsEnabled() != 0) == kAutoMovesSupported);
        CHECK((stdConfig_GetBool(option.pKey, false) != 0) == kAutoMovesSupported);

        REQUIRE(stdConfig_SetBool(option.pKey, true));
        option.pfLoadConfig();
        CHECK((option.pfIsEnabled() != 0) == kAutoMovesSupported);

        option.pfSetEnabled(0);
        CHECK_FALSE(option.pfIsEnabled());
        CHECK((stdConfig_GetBool(option.pKey, true) != 0) == !kAutoMovesSupported);

        // Back to the start for the other option's turn.
        option.pfSetEnabled(1);
    }
}

TEST_CASE("the automatic moves have rows with help in both languages")
{
    SettingsTestContext testContext;
    ConfigTest config;

    LoadBothOptions();
    const JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
    JonesUiGameplayLayout layout;
    const babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(true, values, layout);
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    const babylon::ui::Screen german = JonesUiGameplay_BuildScreen(true, values, layout);
    JonesUiText_SetLanguage(JonesUiLanguage::English);

    JonesUiOptionsData optionsData;
    optionsData.bEnhancedProfile = true;
    const babylon::ui::Screen options = JonesUiOptions_BuildTabScreenForTest(0, optionsData);
    REQUIRE(options.help.size() == options.widgets.size());

    for ( const AutoMoveOption& option : g_aOptions )
    {
        CAPTURE(option.pKey);
        CHECK(values.*option.pValue == kAutoMovesSupported);

        const babylon::ui::Toggle& row = GetRow(screen, layout.*option.pRow);
        CHECK(row.text == option.pLabel);
        CHECK(row.enabled);
        CHECK(row.value == kAutoMovesSupported);
        CHECK(GetRow(german, layout.*option.pRow).text == option.pGermanLabel);

        // The Options tab shows the row and its help.
        std::size_t numRows = 0;
        for ( std::size_t i = 0; i < options.widgets.size(); ++i )
        {
            const babylon::ui::Toggle* pRow =
                std::get_if<babylon::ui::Toggle>(&options.widgets[i]);
            if ( pRow && pRow->text == option.pLabel )
            {
                ++numRows;
                CHECK(pRow->enabled);
                CHECK(options.help[i] == option.pHelp);
            }
        }
        CHECK(numRows == 1);

        JonesUiText_SetLanguage(JonesUiLanguage::German);
        CHECK(JonesUiText_Get(option.pHelp) == std::string(option.pGermanHelp));
        JonesUiText_SetLanguage(JonesUiLanguage::English);
    }
}

TEST_CASE("the rows of the automatic moves switch one option each and are locked in Retail")
{
    SettingsTestContext testContext;
    ConfigTest config;

    const JonesUiGameplayValues retailValues = JonesUiGameplay_LoadValues(false);
    JonesUiGameplayLayout retailLayout;
    const babylon::ui::Screen retail =
        JonesUiGameplay_BuildScreen(false, retailValues, retailLayout);

    for ( const AutoMoveOption& option : g_aOptions )
    {
        CAPTURE(option.pKey);
        const AutoMoveOption& other = OtherOption(option);

        CHECK_FALSE(retailValues.*option.pValue);
        CHECK_FALSE(GetRow(retail, retailLayout.*option.pRow).enabled);
        CHECK_FALSE(GetRow(retail, retailLayout.*option.pRow).value);

        REQUIRE(stdConfig_SetBool(option.pKey, true));
        REQUIRE(stdConfig_SetBool(other.pKey, true));
        LoadBothOptions();

        // Turning the row off changes this option and its key only.
        JonesUiGameplayValues changed = JonesUiGameplay_LoadValues(true);
        changed.*option.pValue = false;
        static_cast<void>(JonesUiGameplay_Apply(changed, true));
        CHECK_FALSE(option.pfIsEnabled());
        CHECK((other.pfIsEnabled() != 0) == kAutoMovesSupported);
        CHECK((stdConfig_GetBool(option.pKey, true) != 0) == !kAutoMovesSupported);
        CHECK(stdConfig_GetBool(other.pKey, false));

        // Retail turns it off, whatever the values say.
        option.pfSetEnabled(1);
        JonesUiGameplayValues forced = retailValues;
        forced.*option.pValue = true;
        static_cast<void>(JonesUiGameplay_Apply(forced, false));
        CHECK_FALSE(option.pfIsEnabled());
        CHECK((stdConfig_GetBool(option.pKey, true) != 0) == !kAutoMovesSupported);
    }
}
