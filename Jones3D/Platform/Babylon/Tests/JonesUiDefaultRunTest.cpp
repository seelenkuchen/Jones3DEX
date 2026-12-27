// Added: the Default to Run default rule, its Gameplay row and its Options style re-evaluation.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <sith/Devices/sithControl.h>

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

    constexpr const char* kDefaultRunHelp =
        "Indy runs by default; hold Left Shift to walk.";
    constexpr const char* kDefaultRunHelpGerman =
        "Indy rennt standardm\xC3\xA4\xC3\x9Fig; halte die linke Umschalttaste zum Gehen "
        "gedr\xC3\xBC" "ckt.";

#ifdef J3D_QOL_IMPROVEMENTS
    constexpr bool kQolBuild = true;
#else
    constexpr bool kQolBuild = false;
#endif

    struct ControlStateGuard
    {
        bool bKeyboardModern = sithControl_IsModernKeyboardStyle();
        int controlOptions = sithControl_g_controlOptions;

        ~ControlStateGuard()
        {
            sithControl_SetModernKeyboardStyle(bKeyboardModern);
            sithControl_g_controlOptions = controlOptions;
        }
    };

    struct LanguageGuard
    {
        JonesUiLanguage language = JonesUiText_GetLanguage();

        LanguageGuard()
        {
            JonesUiText_SetLanguage(JonesUiLanguage::English);
        }

        ~LanguageGuard()
        {
            JonesUiText_SetLanguage(language);
        }
    };
}

TEST_CASE("the Default to Run default follows the build and the keyboard style")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

    sithControl_SetModernKeyboardStyle(true);
    CHECK(sithControl_IsModernKeyboardStyle() == kQolBuild);
    CHECK(sithControl_GetDefaultRun(true) == kQolBuild);
    CHECK_FALSE(sithControl_GetDefaultRun(false));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

    sithControl_SetModernKeyboardStyle(false);
    CHECK_FALSE(sithControl_IsModernKeyboardStyle());
    CHECK_FALSE(sithControl_GetDefaultRun(true));
    CHECK_FALSE(sithControl_GetDefaultRun(false));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

    // A stored false always wins, even with the Modern keyboard in an Enhanced build.
    REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    sithControl_SetModernKeyboardStyle(true);
    CHECK_FALSE(sithControl_GetDefaultRun(true));
    CHECK_FALSE(sithControl_GetDefaultRun(false));

    // A stored true always wins, in every style and profile.
    REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
    sithControl_SetModernKeyboardStyle(false);
    CHECK(sithControl_GetDefaultRun(true));
    CHECK(sithControl_GetDefaultRun(false));
    sithControl_SetModernKeyboardStyle(true);
    CHECK(sithControl_GetDefaultRun(true));
    CHECK(sithControl_GetDefaultRun(false));
}

TEST_CASE("the Default to Run row shows the rule and its help names Shift")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;
    LanguageGuard language;

    sithControl_SetModernKeyboardStyle(true);
    const bool bExpected = sithControl_GetDefaultRun(true);

    JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
    CHECK(values.bDefaultRun == bExpected);
    CHECK_FALSE(JonesUiGameplay_LoadValues(false).bDefaultRun);
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

    JonesUiGameplayLayout layout;
    const babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(true, values, layout);
    REQUIRE(layout.defaultRun < screen.widgets.size());
    const babylon::ui::Toggle* pToggle =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.defaultRun]);
    REQUIRE(pToggle != nullptr);
    CHECK(pToggle->text == "Default to Run");
    CHECK(pToggle->value == bExpected);
    CHECK(pToggle->enabled);

    JonesUiOptionsData optionsData;
    optionsData.bEnhancedProfile = true;
    const babylon::ui::Screen options = JonesUiOptions_BuildTabScreenForTest(0, optionsData);
    bool bFoundHelp = false;
    for ( std::size_t i = 0; i < options.widgets.size(); ++i )
    {
        if ( const babylon::ui::Toggle* pOption =
                std::get_if<babylon::ui::Toggle>(&options.widgets[i]) )
        {
            if ( pOption->text == "Default to Run" )
            {
                REQUIRE(options.help.size() == options.widgets.size());
                CHECK(options.help[i] == kDefaultRunHelp);
                bFoundHelp = true;
            }
        }
    }
    CHECK(bFoundHelp);

    JonesUiText_SetLanguage(JonesUiLanguage::German);
    CHECK(std::string(JonesUiText_Get(kDefaultRunHelp)) == kDefaultRunHelpGerman);
    const babylon::ui::Screen german = JonesUiGameplay_BuildScreen(true, values, layout);
    const babylon::ui::Toggle* pGerman =
        std::get_if<babylon::ui::Toggle>(&german.widgets[layout.defaultRun]);
    REQUIRE(pGerman != nullptr);
    CHECK(pGerman->text == "Immer rennen");
    const babylon::ui::Screen germanOptions =
        JonesUiOptions_BuildTabScreenForTest(0, optionsData);
    bool bFoundGermanHelp = false;
    for ( std::size_t i = 0; i < germanOptions.widgets.size(); ++i )
    {
        if ( const babylon::ui::Toggle* pOption =
                std::get_if<babylon::ui::Toggle>(&germanOptions.widgets[i]) )
        {
            if ( pOption->text == "Immer rennen" )
            {
                REQUIRE(germanOptions.help.size() == germanOptions.widgets.size());
                CHECK(germanOptions.help[i] == kDefaultRunHelpGerman);
                bFoundGermanHelp = true;
            }
        }
    }
    CHECK(bFoundGermanHelp);
}

TEST_CASE("the Default to Run row writes only a changed value")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = 0x04;

    JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
    const bool bDefault = values.bDefaultRun;
    CHECK(bDefault == kQolBuild);

    // Applying the unchanged value leaves the missing key absent.
    static_cast<void>(JonesUiGameplay_Apply(values, true));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
    CHECK(((sithControl_g_controlOptions & 0x02) != 0) == bDefault);

    // Changing the row writes it and sets the control bit.
    values.bDefaultRun = !bDefault;
    static_cast<void>(JonesUiGameplay_Apply(values, true));
    REQUIRE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
    CHECK(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, bDefault) == !bDefault);
    CHECK(((sithControl_g_controlOptions & 0x02) != 0) == !bDefault);

    // A stored value is shown by the row and wins over the style default.
    CHECK(JonesUiGameplay_LoadValues(true).bDefaultRun == !bDefault);
    CHECK(JonesUiGameplay_LoadValues(false).bDefaultRun == !bDefault);
}

TEST_CASE("switching keyboard style re-evaluates Default to Run only while missing")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    JonesControlsConfig controls{};
    JonesUiControlsModel model;

    // Missing key: switching to Classic clears the Modern default in a QOL build.
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = 0x06;
    REQUIRE(JonesUiControls_InitModel(model, controls));
    CHECK(model.bKeyboardModern == kQolBuild);
    model.bKeyboardModern = false;
    REQUIRE(JonesUiControls_Apply(model, controls) == 1);
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
    if ( kQolBuild )
    {
        CHECK_FALSE(sithControl_IsModernKeyboardStyle());
        CHECK((sithControl_g_controlOptions & 0x02) == 0);
    }
    else
    {
        CHECK((sithControl_g_controlOptions & 0x02) != 0);
    }

    // Stored value present: switching the style leaves the control bit alone.
    REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    sithControl_SetModernKeyboardStyle(false);
    sithControl_g_controlOptions = 0x06;
    REQUIRE(JonesUiControls_InitModel(model, controls));
    model.bKeyboardModern = true;
    REQUIRE(JonesUiControls_Apply(model, controls) == 1);
    CHECK(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
    CHECK_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
    CHECK((sithControl_g_controlOptions & 0x02) != 0);

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&controls);
}
