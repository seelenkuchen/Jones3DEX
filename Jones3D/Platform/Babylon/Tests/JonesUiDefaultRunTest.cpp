// Added: the Default to Run setting per keyboard style, its Gameplay row and its Options
// style-switch behavior.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <sith/Devices/sithControl.h>

#include <cstring>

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

    bool DefaultRunBit()
    {
        return (sithControl_g_controlOptions & 0x02) != 0;
    }

    void SetDefaultRunBit(bool bOn)
    {
        if ( bOn )
        {
            sithControl_g_controlOptions |= 0x02;
        }
        else
        {
            sithControl_g_controlOptions &= ~0x02;
        }
    }

    bool IsKey(const SithControlDefaultRunSetting& setting, const char* pKey)
    {
        return std::strcmp(setting.pKey, pKey) == 0;
    }
}

TEST_CASE("the Default to Run setting picks the key and default of the keyboard style")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

    sithControl_SetModernKeyboardStyle(true);
    const SithControlDefaultRunSetting modernSetting = sithControl_GetDefaultRunSetting(true);
    if ( kQolBuild )
    {
        CHECK(IsKey(modernSetting, SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
        CHECK(modernSetting.bDefault);
        CHECK(sithControl_GetDefaultRun(true));
    }
    else
    {
        CHECK(IsKey(modernSetting, SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
        CHECK_FALSE(modernSetting.bDefault);
        CHECK_FALSE(sithControl_GetDefaultRun(true));
    }
    CHECK_FALSE(sithControl_GetDefaultRun(false));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

    sithControl_SetModernKeyboardStyle(false);
    const SithControlDefaultRunSetting classicSetting = sithControl_GetDefaultRunSetting(true);
    CHECK(IsKey(classicSetting, SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
    CHECK_FALSE(classicSetting.bDefault);
    CHECK_FALSE(sithControl_GetDefaultRun(true));
    CHECK_FALSE(sithControl_GetDefaultRun(false));

    // The Classic key never changes the Modern style.
    REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    sithControl_SetModernKeyboardStyle(true);
    CHECK(sithControl_GetDefaultRun(true) == kQolBuild);
    sithControl_SetModernKeyboardStyle(false);
    CHECK_FALSE(sithControl_GetDefaultRun(true));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));

    // The Classic key is the Classic setting, true or false.
    REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
    sithControl_SetModernKeyboardStyle(false);
    CHECK(sithControl_GetDefaultRun(true));
    CHECK(sithControl_GetDefaultRun(false));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));

    if ( kQolBuild )
    {
        // The Modern key is the Modern setting, true or false; Classic ignores it.
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));
        sithControl_SetModernKeyboardStyle(true);
        CHECK_FALSE(sithControl_GetDefaultRun(true));
        sithControl_SetModernKeyboardStyle(false);
        CHECK(sithControl_GetDefaultRun(true));
        CHECK(sithControl_GetDefaultRun(false));

        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, true));
        sithControl_SetModernKeyboardStyle(true);
        CHECK(sithControl_GetDefaultRun(true));
        sithControl_SetModernKeyboardStyle(false);
        CHECK_FALSE(sithControl_GetDefaultRun(true));
    }
    else
    {
        // QOL-off uses only the original key.
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));
        CHECK(sithControl_GetDefaultRun(true));
        CHECK(sithControl_GetDefaultRun(false));
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, true));
        CHECK_FALSE(sithControl_GetDefaultRun(true));
        CHECK_FALSE(sithControl_GetDefaultRun(false));
    }
}

TEST_CASE("the Default to Run row shows the active keyboard style's setting")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    sithControl_SetModernKeyboardStyle(true);

    if ( kQolBuild )
    {
        // A stored Classic false does not turn the Modern row off.
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
        JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
        CHECK(values.bDefaultRun);
        CHECK(std::strcmp(values.pDefaultRunKey, SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN) == 0);
        CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
        JonesUiGameplayLayout layout;
        const babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(true, values, layout);
        REQUIRE(layout.defaultRun < screen.widgets.size());
        const babylon::ui::Toggle* pToggle =
            std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.defaultRun]);
        REQUIRE(pToggle != nullptr);
        CHECK(pToggle->value);
        CHECK_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));

        // Stored Classic true shows on under Classic.
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
        sithControl_SetModernKeyboardStyle(false);
        values = JonesUiGameplay_LoadValues(true);
        CHECK(values.bDefaultRun);
        CHECK(std::strcmp(values.pDefaultRunKey, SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN) == 0);
        const babylon::ui::Screen classicScreen =
            JonesUiGameplay_BuildScreen(true, values, layout);
        const babylon::ui::Toggle* pClassicToggle =
            std::get_if<babylon::ui::Toggle>(&classicScreen.widgets[layout.defaultRun]);
        REQUIRE(pClassicToggle != nullptr);
        CHECK(pClassicToggle->value);
        CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));

        // A stored Modern false shows off under Modern and leaves Classic true.
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));
        sithControl_SetModernKeyboardStyle(true);
        values = JonesUiGameplay_LoadValues(true);
        CHECK_FALSE(values.bDefaultRun);
        CHECK(std::strcmp(values.pDefaultRunKey, SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN) == 0);
        sithControl_SetModernKeyboardStyle(false);
        CHECK(JonesUiGameplay_LoadValues(true).bDefaultRun);
        CHECK(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    }
    else
    {
        // QOL-off shows and changes only the original key.
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
        JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
        CHECK_FALSE(values.bDefaultRun);
        CHECK(std::strcmp(values.pDefaultRunKey, SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN) == 0);
        JonesUiGameplayLayout layout;
        const babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(true, values, layout);
        REQUIRE(layout.defaultRun < screen.widgets.size());
        const babylon::ui::Toggle* pToggle =
            std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.defaultRun]);
        REQUIRE(pToggle != nullptr);
        CHECK_FALSE(pToggle->value);

        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
        values = JonesUiGameplay_LoadValues(true);
        CHECK(values.bDefaultRun);
        CHECK(std::strcmp(values.pDefaultRunKey, SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN) == 0);

        // The Modern key is ignored.
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));
        CHECK(values.bDefaultRun);
    }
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
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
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

TEST_CASE("the Default to Run row writes only a changed value to the active style's key")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = 0x04;
    const SithControlDefaultRunSetting setting = sithControl_GetDefaultRunSetting(true);
    const char* pOtherKey = IsKey(setting, SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN)
        ? SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN
        : SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN;

    JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
    const bool bDefault = values.bDefaultRun;
    CHECK(bDefault == kQolBuild);

    // Applying the unchanged value leaves both keys absent.
    static_cast<void>(JonesUiGameplay_Apply(values, true));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
    CHECK(DefaultRunBit() == bDefault);

    // Changing the row writes only the active style's key and sets the control bit.
    values.bDefaultRun = !bDefault;
    static_cast<void>(JonesUiGameplay_Apply(values, true));
    REQUIRE(stdConfig_Contains(setting.pKey));
    CHECK(stdConfig_GetBool(setting.pKey, bDefault) == !bDefault);
    CHECK_FALSE(stdConfig_Contains(pOtherKey));
    CHECK(DefaultRunBit() == !bDefault);

    // The row now shows the stored value for that style, and the other style is untouched.
    CHECK(JonesUiGameplay_LoadValues(true).bDefaultRun == !bDefault);
    CHECK(JonesUiGameplay_LoadValues(false).bDefaultRun == !bDefault);

    // Classic writes only the original key.
    if ( kQolBuild )
    {
        sithControl_SetModernKeyboardStyle(false);
        const SithControlDefaultRunSetting classicSetting =
            sithControl_GetDefaultRunSetting(true);
        CHECK(IsKey(classicSetting, SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
        static_cast<void>(stdConfig_Remove(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
        values = JonesUiGameplay_LoadValues(true);
        CHECK_FALSE(values.bDefaultRun);
        static_cast<void>(JonesUiGameplay_Apply(values, true));
        CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
        values.bDefaultRun = true;
        static_cast<void>(JonesUiGameplay_Apply(values, true));
        REQUIRE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
        CHECK(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
        CHECK(DefaultRunBit());
        CHECK(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
        CHECK_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, true));
    }
}

TEST_CASE("applying the Gameplay screen untouched writes neither Default to Run key")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = 0x04;

    JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
    static_cast<void>(JonesUiGameplay_Apply(values, true));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

    // A stored Classic false is not touched by the Modern row.
    REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    values = JonesUiGameplay_LoadValues(true);
    CHECK(values.bDefaultRun == kQolBuild);
    static_cast<void>(JonesUiGameplay_Apply(values, true));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    CHECK_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));

    // A stored Classic true is not touched by the Modern row either.
    REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
    values = JonesUiGameplay_LoadValues(true);
    CHECK(values.bDefaultRun);
    static_cast<void>(JonesUiGameplay_Apply(values, true));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    CHECK(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));

    // Classic leaves the Modern key untouched too.
    sithControl_SetModernKeyboardStyle(false);
    values = JonesUiGameplay_LoadValues(true);
    CHECK(values.bDefaultRun);
    static_cast<void>(JonesUiGameplay_Apply(values, true));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    CHECK(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
}

TEST_CASE("switching keyboard style applies the other style's setting at once")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    JonesControlsConfig controls{};
    JonesUiControlsModel model;

    if ( kQolBuild )
    {
        // Missing keys: Modern default on, Classic default off.
        sithControl_SetModernKeyboardStyle(true);
        SetDefaultRunBit(true);
        REQUIRE(JonesUiControls_InitModel(model, controls));
        model.bKeyboardModern = false;
        REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        CHECK_FALSE(sithControl_IsModernKeyboardStyle());
        CHECK_FALSE(DefaultRunBit());
        CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
        CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

        REQUIRE(JonesUiControls_InitModel(model, controls));
        model.bKeyboardModern = true;
        REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        CHECK(sithControl_IsModernKeyboardStyle());
        CHECK(DefaultRunBit());
        CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
        CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

        // Stored values: Modern false, Classic true.
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
        SetDefaultRunBit(true);
        REQUIRE(JonesUiControls_InitModel(model, controls));
        model.bKeyboardModern = false;
        REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        CHECK(DefaultRunBit());
        CHECK_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, true));
        REQUIRE(JonesUiControls_InitModel(model, controls));
        model.bKeyboardModern = true;
        REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        CHECK_FALSE(DefaultRunBit());
        CHECK(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    }
    else
    {
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
        SetDefaultRunBit(true);
        REQUIRE(JonesUiControls_InitModel(model, controls));
        REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        CHECK(DefaultRunBit());
        CHECK(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    }

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&controls);
}

TEST_CASE("a style change with a stale Gameplay row writes no key to the new style")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    if ( !kQolBuild )
    {
        return;
    }

    JonesControlsConfig controls{};
    JonesUiControlsModel model;

    for ( int order = 0; order < 2; ++order )
    {
        static_cast<void>(stdConfig_Remove(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
        static_cast<void>(stdConfig_Remove(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
        sithControl_SetModernKeyboardStyle(true);
        sithControl_g_controlOptions = 0x04;

        // The Gameplay tab loaded Modern's default true before the Controls tab changed style.
        JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
        CHECK(values.bDefaultRun);
        REQUIRE(JonesUiControls_InitModel(model, controls));
        model.bKeyboardModern = false;

        if ( order == 0 )
        {
            // Options order: Gameplay apply first, then Controls.
            static_cast<void>(JonesUiGameplay_Apply(values, true));
            REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        }
        else
        {
            // Controls first, then a later Gameplay apply with the stale values.
            REQUIRE(JonesUiControls_Apply(model, controls) == 1);
            static_cast<void>(JonesUiGameplay_Apply(values, true));
        }

        CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
        CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
        CHECK_FALSE(DefaultRunBit());
        CHECK_FALSE(JonesUiGameplay_LoadValues(true).bDefaultRun);
        CHECK(std::strcmp(JonesUiGameplay_LoadValues(true).pDefaultRunKey,
            SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN) == 0);
    }

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&controls);
}

TEST_CASE("both row and style changes in one Apply keep the row's change with the old style")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    if ( !kQolBuild )
    {
        return;
    }

    JonesControlsConfig controls{};
    JonesUiControlsModel model;

    for ( int order = 0; order < 2; ++order )
    {
        static_cast<void>(stdConfig_Remove(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
        static_cast<void>(stdConfig_Remove(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
        REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));
        sithControl_SetModernKeyboardStyle(true);
        sithControl_g_controlOptions = 0x04;

        // Row loaded Modern false, changed to true while Modern was active.
        JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
        CHECK_FALSE(values.bDefaultRun);
        values.bDefaultRun = true;
        REQUIRE(JonesUiControls_InitModel(model, controls));
        model.bKeyboardModern = false;

        if ( order == 0 )
        {
            static_cast<void>(JonesUiGameplay_Apply(values, true));
            REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        }
        else
        {
            REQUIRE(JonesUiControls_Apply(model, controls) == 1);
            static_cast<void>(JonesUiGameplay_Apply(values, true));
        }

        // The row's change went to the Modern key; Classic's key is untouched and off.
        CHECK(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));
        CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
        CHECK_FALSE(sithControl_IsModernKeyboardStyle());
        CHECK_FALSE(DefaultRunBit());
        CHECK_FALSE(JonesUiGameplay_LoadValues(true).bDefaultRun);
        CHECK(std::strcmp(JonesUiGameplay_LoadValues(true).pDefaultRunKey,
            SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN) == 0);
    }

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&controls);
}

TEST_CASE("a switched-off Modern setting survives a restart and leaves Classic alone")
{
    SettingsTestContext testContext;
    ConfigTest config;
    ControlStateGuard guard;

    if ( !kQolBuild )
    {
        return;
    }

    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = 0x04;
    REQUIRE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));

    JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
    CHECK(values.bDefaultRun);
    values.bDefaultRun = false;
    static_cast<void>(JonesUiGameplay_Apply(values, true));
    REQUIRE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    CHECK_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, true));
    CHECK(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    CHECK_FALSE(sithControl_GetDefaultRun(true));

    // The row switched off is remembered after a restart, even with Modern keyboard.
    stdConfig_Shutdown();
    stdJSON_Shutdown();
    REQUIRE(stdJSON_Startup());
    REQUIRE(stdConfig_Startup(kConfigPath));
    CHECK_FALSE(sithControl_GetDefaultRun(true));
    CHECK_FALSE(JonesUiGameplay_LoadValues(true).bDefaultRun);
    CHECK(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));

    // Classic still uses its own stored true.
    sithControl_SetModernKeyboardStyle(false);
    CHECK(sithControl_GetDefaultRun(true));
    CHECK(JonesUiGameplay_LoadValues(true).bDefaultRun);
}
