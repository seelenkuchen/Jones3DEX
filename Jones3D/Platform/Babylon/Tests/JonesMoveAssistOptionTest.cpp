// Added: the Easier climbing option's config key, Gameplay row and Options help tests.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <sith/Gameplay/sithMoveAssist.h>

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

#if defined J3D_QOL_IMPROVEMENTS && !defined J3D_SPEEDRUN_BUILD
    constexpr bool kMoveAssistSupported = true;
#else
    constexpr bool kMoveAssistSupported = false;
#endif
}

TEST_CASE("easier moves reads its config key without writing it until changed")
{
    SettingsTestContext testContext;
    ConfigTest config;

    CHECK_FALSE(stdConfig_Contains(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES));
    sithMoveAssist_LoadConfig();
    CHECK(sithMoveAssist_IsEnabled() == kMoveAssistSupported);
    CHECK_FALSE(stdConfig_Contains(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES));

    // Accepting the unchanged value writes nothing.
    sithMoveAssist_SetEnabled(kMoveAssistSupported ? 1 : 0);
    CHECK_FALSE(stdConfig_Contains(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES));

    REQUIRE(stdConfig_SetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, false));
    sithMoveAssist_LoadConfig();
    CHECK_FALSE(sithMoveAssist_IsEnabled());

    REQUIRE(stdConfig_SetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, true));
    sithMoveAssist_LoadConfig();
    CHECK(sithMoveAssist_IsEnabled() == kMoveAssistSupported);

    // A change from off writes the key in a supported build; unsupported builds stay off.
    REQUIRE(stdConfig_SetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, false));
    sithMoveAssist_LoadConfig();
    sithMoveAssist_SetEnabled(1);
    CHECK(sithMoveAssist_IsEnabled() == kMoveAssistSupported);
    if ( kMoveAssistSupported )
    {
        CHECK(stdConfig_GetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, false));
    }
    else
    {
        CHECK_FALSE(stdConfig_GetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, true));
    }

    sithMoveAssist_SetEnabled(0);
    CHECK_FALSE(sithMoveAssist_IsEnabled());
    if ( kMoveAssistSupported )
    {
        CHECK_FALSE(stdConfig_GetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, true));
    }
}

TEST_CASE("the easier climbing row reads, writes and is locked in Retail")
{
    SettingsTestContext testContext;
    ConfigTest config;

    sithMoveAssist_LoadConfig();
    const JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
    CHECK(values.bEasierMoves == kMoveAssistSupported);

    JonesUiGameplayLayout layout;
    const babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(true, values, layout);
    REQUIRE(layout.easierMoves < screen.widgets.size());
    const babylon::ui::Toggle* pToggle =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.easierMoves]);
    REQUIRE(pToggle != nullptr);
    CHECK(pToggle->text == "Easier climbing");
    CHECK(pToggle->enabled);
    CHECK(pToggle->value == kMoveAssistSupported);

    CHECK(JonesUiText_Get("Grab ledges and push blocks from a less exact position.") ==
        std::string("Grab ledges and push blocks from a less exact position."));
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    CHECK(JonesUiText_Get("Grab ledges and push blocks from a less exact position.") ==
        std::string("Kanten greifen und Bl\xC3\xB6""cke schieben, ohne ganz genau zu stehen."));
    const babylon::ui::Screen german = JonesUiGameplay_BuildScreen(true, values, layout);
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    const babylon::ui::Toggle* pGerman =
        std::get_if<babylon::ui::Toggle>(&german.widgets[layout.easierMoves]);
    REQUIRE(pGerman != nullptr);
    CHECK(pGerman->text == "Leichteres Klettern");

    // The Options tab shows the row and its help.
    JonesUiOptionsData optionsData;
    optionsData.bEnhancedProfile = true;
    const babylon::ui::Screen options =
        JonesUiOptions_BuildTabScreenForTest(0, optionsData);
    bool bFoundRow = false;
    bool bFoundHelp = false;
    for ( std::size_t i = 0; i < options.widgets.size(); ++i )
    {
        if ( const babylon::ui::Toggle* pOption =
                std::get_if<babylon::ui::Toggle>(&options.widgets[i]) )
        {
            if ( pOption->text == "Easier climbing" )
            {
                bFoundRow = true;
                CHECK(pOption->enabled);
                REQUIRE(options.help.size() == options.widgets.size());
                CHECK(options.help[i] ==
                    "Grab ledges and push blocks from a less exact position.");
                bFoundHelp = true;
            }
        }
    }
    CHECK(bFoundRow);
    CHECK(bFoundHelp);

    // Retail hides the row's value and locks it.
    const JonesUiGameplayValues retailValues = JonesUiGameplay_LoadValues(false);
    CHECK_FALSE(retailValues.bEasierMoves);
    JonesUiGameplayLayout retailLayout;
    const babylon::ui::Screen retail = JonesUiGameplay_BuildScreen(false, retailValues,
        retailLayout);
    REQUIRE(retailLayout.easierMoves < retail.widgets.size());
    const babylon::ui::Toggle* pRetail =
        std::get_if<babylon::ui::Toggle>(&retail.widgets[retailLayout.easierMoves]);
    REQUIRE(pRetail != nullptr);
    CHECK_FALSE(pRetail->enabled);
    CHECK_FALSE(pRetail->value);

    if ( kMoveAssistSupported )
    {
        // Applying an unchanged value writes no key.
        REQUIRE(stdConfig_SetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, true));
        sithMoveAssist_LoadConfig();
        const JonesUiGameplayValues loaded = JonesUiGameplay_LoadValues(true);
        static_cast<void>(JonesUiGameplay_Apply(loaded, true));
        CHECK(sithMoveAssist_IsEnabled());
        CHECK(stdConfig_GetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, true));

        // Changing the row writes the key and changes the running state.
        JonesUiGameplayValues changed = loaded;
        changed.bEasierMoves = false;
        static_cast<void>(JonesUiGameplay_Apply(changed, true));
        CHECK_FALSE(sithMoveAssist_IsEnabled());
        CHECK_FALSE(stdConfig_GetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, true));

        // Retail turns it off and writes the key off.
        sithMoveAssist_SetEnabled(1);
        static_cast<void>(JonesUiGameplay_Apply(retailValues, false));
        CHECK_FALSE(sithMoveAssist_IsEnabled());
        CHECK_FALSE(stdConfig_GetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, true));
    }
    else
    {
        static_cast<void>(JonesUiGameplay_Apply(retailValues, false));
        CHECK_FALSE(sithMoveAssist_IsEnabled());
    }
}
