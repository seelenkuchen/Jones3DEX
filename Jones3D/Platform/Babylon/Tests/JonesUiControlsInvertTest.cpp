// Added: tests of the Controls tab's mouse and right-stick camera invert rows and settings.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Play/JonesControl.h>

#include <sith/Engine/sithModernCamera.h>

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

    const babylon::ui::Toggle* FindToggle(const babylon::ui::Screen& screen,
        const char* pText, std::size_t* pIndex = nullptr)
    {
        for ( std::size_t i = 0; i < screen.widgets.size(); ++i )
        {
            if ( const babylon::ui::Toggle* pToggle =
                    std::get_if<babylon::ui::Toggle>(&screen.widgets[i]) )
            {
                if ( pToggle->text == pText )
                {
                    if ( pIndex )
                    {
                        *pIndex = i;
                    }
                    return pToggle;
                }
            }
        }
        return nullptr;
    }

    struct LanguageGuard
    {
        LanguageGuard()
        {
            JonesUiText_SetLanguage(JonesUiLanguage::English);
        }

        ~LanguageGuard()
        {
            JonesUiText_SetLanguage(JonesUiLanguage::English);
        }
    };

#ifdef J3D_QOL_IMPROVEMENTS
    constexpr bool kInvertSupported = true;
#else
    constexpr bool kInvertSupported = false;
#endif
}

TEST_CASE("the Controls tab puts the invert rows under their styles with help")
{
    LanguageGuard language;
    SettingsTestContext testContext;
    ConfigTest config;

    sithModernCamera_ResetGlobals();
    JonesControlsConfig controls{};

    JonesUiOptionsData data;
    data.bEnhancedProfile = true;
    data.pControlsConfig  = &controls;

    JonesUiControlsLayout layout;
    const babylon::ui::Screen screen = JonesUiOptions_BuildTabScreenForTest(1, data, &layout);
    REQUIRE(layout.keyboardStyle < screen.widgets.size());
    REQUIRE(layout.invertMouseY < screen.widgets.size());
    REQUIRE(layout.invertMouseX < screen.widgets.size());
    REQUIRE(layout.gamepadStyle < screen.widgets.size());
    REQUIRE(layout.invertY < screen.widgets.size());
    REQUIRE(layout.invertX < screen.widgets.size());
    REQUIRE(layout.rumble < screen.widgets.size());
    CHECK(layout.invertMouseY == layout.keyboardStyle + 1);
    CHECK(layout.invertMouseX == layout.invertMouseY + 1);
    CHECK(layout.gamepadStyle == layout.invertMouseX + 1);
    CHECK(layout.invertY == layout.gamepadStyle + 1);
    CHECK(layout.invertX == layout.invertY + 1);
    CHECK(layout.rumble == layout.invertX + 1);

    const babylon::ui::Choice* pKeyboardStyle =
        std::get_if<babylon::ui::Choice>(&screen.widgets[layout.keyboardStyle]);
    REQUIRE(pKeyboardStyle != nullptr);
    CHECK(pKeyboardStyle->text == "Keyboard & mouse style");

    const babylon::ui::Toggle* pInvertMouseY =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.invertMouseY]);
    REQUIRE(pInvertMouseY != nullptr);
    CHECK(pInvertMouseY->text == "Invert mouse Y axis");
    CHECK_FALSE(pInvertMouseY->value);
    CHECK(pInvertMouseY->enabled == kInvertSupported);

    const babylon::ui::Toggle* pInvertMouseX =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.invertMouseX]);
    REQUIRE(pInvertMouseX != nullptr);
    CHECK(pInvertMouseX->text == "Invert mouse X axis");
    CHECK_FALSE(pInvertMouseX->value);
    CHECK(pInvertMouseX->enabled == kInvertSupported);

    const babylon::ui::Choice* pStyle =
        std::get_if<babylon::ui::Choice>(&screen.widgets[layout.gamepadStyle]);
    REQUIRE(pStyle != nullptr);
    CHECK(pStyle->text == "Gamepad style");

    const babylon::ui::Toggle* pInvertY =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.invertY]);
    REQUIRE(pInvertY != nullptr);
    CHECK(pInvertY->text == "Invert Y axis");
    CHECK_FALSE(pInvertY->value);
    CHECK(pInvertY->enabled == kInvertSupported);

    const babylon::ui::Toggle* pInvertX =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.invertX]);
    REQUIRE(pInvertX != nullptr);
    CHECK(pInvertX->text == "Invert X axis");
    CHECK_FALSE(pInvertX->value);
    CHECK(pInvertX->enabled == kInvertSupported);

    REQUIRE(screen.help.size() == screen.widgets.size());
    CHECK(screen.help[layout.invertMouseY] ==
        "Flip up and down on the mouse camera. Needs the Modern keyboard & mouse style.");
    CHECK(screen.help[layout.invertMouseX] ==
        "Flip left and right on the mouse camera. Needs the Modern keyboard & mouse style.");
    CHECK(screen.help[layout.invertY] == "Flip up and down on the right stick's camera.");
    CHECK(screen.help[layout.invertX] == "Flip left and right on the right stick's camera.");

    // The rows stay enabled in the Classic styles.
    const bool bSavedModernKeyboard = sithControl_IsModernKeyboardStyle();
    const bool bSavedModernGamepad  = sithControl_IsModernGamepadStyle();
    sithControl_SetModernKeyboardStyle(false);
    sithControl_SetModernGamepadStyle(false);
    JonesUiControlsLayout classicLayout;
    const babylon::ui::Screen classic =
        JonesUiOptions_BuildTabScreenForTest(1, data, &classicLayout);
    const babylon::ui::Toggle* pClassicMouseY =
        std::get_if<babylon::ui::Toggle>(&classic.widgets[classicLayout.invertMouseY]);
    const babylon::ui::Toggle* pClassicMouseX =
        std::get_if<babylon::ui::Toggle>(&classic.widgets[classicLayout.invertMouseX]);
    const babylon::ui::Toggle* pClassicY =
        std::get_if<babylon::ui::Toggle>(&classic.widgets[classicLayout.invertY]);
    const babylon::ui::Toggle* pClassicX =
        std::get_if<babylon::ui::Toggle>(&classic.widgets[classicLayout.invertX]);
    REQUIRE(pClassicMouseY != nullptr);
    REQUIRE(pClassicMouseX != nullptr);
    REQUIRE(pClassicY != nullptr);
    REQUIRE(pClassicX != nullptr);
    CHECK(pClassicMouseY->enabled == kInvertSupported);
    CHECK(pClassicMouseX->enabled == kInvertSupported);
    CHECK(pClassicY->enabled == kInvertSupported);
    CHECK(pClassicX->enabled == kInvertSupported);
    sithControl_SetModernKeyboardStyle(bSavedModernKeyboard);
    sithControl_SetModernGamepadStyle(bSavedModernGamepad);

    // The Retail profile does not lock the invert rows.
    data.bEnhancedProfile = false;
    JonesUiControlsLayout retailLayout;
    const babylon::ui::Screen retail =
        JonesUiOptions_BuildTabScreenForTest(1, data, &retailLayout);
    const babylon::ui::Toggle* pRetailMouseY =
        std::get_if<babylon::ui::Toggle>(&retail.widgets[retailLayout.invertMouseY]);
    const babylon::ui::Toggle* pRetailMouseX =
        std::get_if<babylon::ui::Toggle>(&retail.widgets[retailLayout.invertMouseX]);
    const babylon::ui::Toggle* pRetailY =
        std::get_if<babylon::ui::Toggle>(&retail.widgets[retailLayout.invertY]);
    const babylon::ui::Toggle* pRetailX =
        std::get_if<babylon::ui::Toggle>(&retail.widgets[retailLayout.invertX]);
    REQUIRE(pRetailMouseY != nullptr);
    REQUIRE(pRetailMouseX != nullptr);
    REQUIRE(pRetailY != nullptr);
    REQUIRE(pRetailX != nullptr);
    CHECK(pRetailMouseY->enabled == kInvertSupported);
    CHECK(pRetailMouseX->enabled == kInvertSupported);
    CHECK(pRetailY->enabled == kInvertSupported);
    CHECK(pRetailX->enabled == kInvertSupported);

    // German row names and help.
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    JonesUiControlsLayout germanLayout;
    const babylon::ui::Screen german =
        JonesUiOptions_BuildTabScreenForTest(1, data, &germanLayout);
    REQUIRE(german.help.size() == german.widgets.size());
    const babylon::ui::Toggle* pGermanMouseY =
        std::get_if<babylon::ui::Toggle>(&german.widgets[germanLayout.invertMouseY]);
    const babylon::ui::Toggle* pGermanMouseX =
        std::get_if<babylon::ui::Toggle>(&german.widgets[germanLayout.invertMouseX]);
    const babylon::ui::Toggle* pGermanY =
        std::get_if<babylon::ui::Toggle>(&german.widgets[germanLayout.invertY]);
    const babylon::ui::Toggle* pGermanX =
        std::get_if<babylon::ui::Toggle>(&german.widgets[germanLayout.invertX]);
    REQUIRE(pGermanMouseY != nullptr);
    REQUIRE(pGermanMouseX != nullptr);
    REQUIRE(pGermanY != nullptr);
    REQUIRE(pGermanX != nullptr);
    CHECK(pGermanMouseY->text == "Maus-Y-Achse umkehren");
    CHECK(pGermanMouseX->text == "Maus-X-Achse umkehren");
    CHECK(pGermanY->text == "Y-Achse umkehren");
    CHECK(pGermanX->text == "X-Achse umkehren");
    CHECK(german.help[germanLayout.invertMouseY] ==
        "Kehrt oben und unten bei der Mauskamera um. Braucht den modernen Stil "
        "f\xC3\xBCr Tastatur & Maus.");
    CHECK(german.help[germanLayout.invertMouseX] ==
        "Kehrt links und rechts bei der Mauskamera um. Braucht den modernen Stil "
        "f\xC3\xBCr Tastatur & Maus.");
    CHECK(german.help[germanLayout.invertY] ==
        "Kehrt oben und unten bei der Kamera auf dem rechten Stick um.");
    CHECK(german.help[germanLayout.invertX] ==
        "Kehrt links und rechts bei der Kamera auf dem rechten Stick um.");
}

TEST_CASE("the invert rows read, write only changes and apply independently to the camera")
{
    SettingsTestContext testContext;
    ConfigTest config;

    sithModernCamera_ResetGlobals();
    JonesControlsConfig controls{};

    JonesUiControlsModel model;
    REQUIRE(JonesUiControls_InitModel(model, controls));
    CHECK_FALSE(model.bInvertX);
    CHECK_FALSE(model.bInvertY);
    CHECK_FALSE(model.bInvertMouseX);
    CHECK_FALSE(model.bInvertMouseY);

    // Applying the unchanged rows writes no key and keeps both camera pairs off.
    REQUIRE(JonesUiControls_Apply(model, controls) == 1);
    CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX));
    CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY));
    CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));
    CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY));
    CHECK_FALSE(sithModernCamera_GetInvertX());
    CHECK_FALSE(sithModernCamera_GetInvertY());
    CHECK_FALSE(sithModernCamera_GetInvertMouseX());
    CHECK_FALSE(sithModernCamera_GetInvertMouseY());

    if ( kInvertSupported )
    {
        REQUIRE(JonesUiControls_InitModel(model, controls));
        model.bInvertX = true;
        REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        CHECK(sithModernCamera_GetInvertX());
        CHECK_FALSE(sithModernCamera_GetInvertY());
        CHECK_FALSE(sithModernCamera_GetInvertMouseX());
        CHECK_FALSE(sithModernCamera_GetInvertMouseY());
        CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX, false));
        CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY));
        CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));
        CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY));

        // Saving both stick keys and reading them back into a new model.
        REQUIRE(JonesUiControls_InitModel(model, controls));
        CHECK(model.bInvertX);
        CHECK_FALSE(model.bInvertY);
        model.bInvertY = true;
        REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        CHECK(sithModernCamera_GetInvertX());
        CHECK(sithModernCamera_GetInvertY());
        CHECK_FALSE(sithModernCamera_GetInvertMouseX());
        CHECK_FALSE(sithModernCamera_GetInvertMouseY());
        CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX, false));
        CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY, false));
        CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));
        CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY));

        // The mouse pair is independent and reads back the same way.
        REQUIRE(JonesUiControls_InitModel(model, controls));
        CHECK(model.bInvertX);
        CHECK(model.bInvertY);
        model.bInvertMouseY = true;
        REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        CHECK(sithModernCamera_GetInvertMouseY());
        CHECK_FALSE(sithModernCamera_GetInvertMouseX());
        CHECK(sithModernCamera_GetInvertX());
        CHECK(sithModernCamera_GetInvertY());
        CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY, false));
        CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));

        REQUIRE(JonesUiControls_InitModel(model, controls));
        CHECK(model.bInvertMouseY);
        CHECK_FALSE(model.bInvertMouseX);
        model.bInvertMouseX = true;
        REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        CHECK(sithModernCamera_GetInvertMouseX());
        CHECK(sithModernCamera_GetInvertMouseY());
        CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX, false));
        CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY, false));

        REQUIRE(JonesUiControls_InitModel(model, controls));
        CHECK(model.bInvertMouseX);
        CHECK(model.bInvertMouseY);

        // Reset turns the running settings off.
        sithModernCamera_ResetGlobals();
        CHECK_FALSE(sithModernCamera_GetInvertX());
        CHECK_FALSE(sithModernCamera_GetInvertY());
        CHECK_FALSE(sithModernCamera_GetInvertMouseX());
        CHECK_FALSE(sithModernCamera_GetInvertMouseY());
    }
    else
    {
        REQUIRE(JonesUiControls_InitModel(model, controls));
        model.bInvertX = true;
        model.bInvertY = true;
        model.bInvertMouseX = true;
        model.bInvertMouseY = true;
        REQUIRE(JonesUiControls_Apply(model, controls) == 1);
        CHECK_FALSE(sithModernCamera_GetInvertX());
        CHECK_FALSE(sithModernCamera_GetInvertY());
        CHECK_FALSE(sithModernCamera_GetInvertMouseX());
        CHECK_FALSE(sithModernCamera_GetInvertMouseY());
        CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX));
        CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY));
        CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));
        CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY));
    }

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&controls);
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST_CASE("toggling the stick invert rows on the Controls tab writes and applies them")
{
    SettingsTestContext testContext;
    ConfigTest config;

    StdDisplayEnvironment env;
    StdDisplayInfo info;
    std::vector<StdVideoMode> aModes;
    BuildDisplayEnv(env, info, aModes);

    JonesDisplaySettings display = DefaultDisplaySettings();
    JonesSoundSettings sound{};
    sound.maxSoundVolume = 1.0f;
    JonesControlsConfig controls{};

    sithModernCamera_ResetGlobals();

    JonesUiOptionsData data;
    data.bEnhancedProfile = true;
    data.pDisplayEnv      = &env;
    data.pDisplaySettings = &display;
    data.pSoundSettings   = &sound;
    data.pControlsConfig  = &controls;

    REQUIRE_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX));
    REQUIRE_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY));

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);

    // Focus order on the empty-scheme Controls tab: Scheme, New, Mouse camera, Keyboard & mouse
    // style, Invert mouse Y axis, Invert mouse X axis, Gamepad style, Invert Y axis, Invert X
    // axis, Rumble, Apply.
    testContext.platform.PushKey(platform::Key::E); // Controls
    for ( int cur = 0; cur < 7; ++cur )
    {
        testContext.platform.PushKey(platform::Key::Down); // Invert Y axis
    }
    testContext.platform.PushKey(platform::Key::Enter); // Y on
    for ( int cur = 0; cur < 3; ++cur )
    {
        testContext.platform.PushKey(platform::Key::Down); // Apply
    }
    testContext.platform.PushKey(platform::Key::Enter);

    REQUIRE(JonesUiOptions_RunOptionsScreen(ui, &painter, data) == 1);
    CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY, false));
    CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX));
    CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));
    CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY));
    CHECK(sithModernCamera_GetInvertY());
    CHECK_FALSE(sithModernCamera_GetInvertX());

    // The second pass toggles X on and keeps Y from the saved camera state.
    testContext.platform.PushKey(platform::Key::E); // Controls
    for ( int cur = 0; cur < 8; ++cur )
    {
        testContext.platform.PushKey(platform::Key::Down); // Invert X axis
    }
    testContext.platform.PushKey(platform::Key::Enter); // X on
    testContext.platform.PushKey(platform::Key::Down);  // Rumble
    testContext.platform.PushKey(platform::Key::Down);  // Apply
    testContext.platform.PushKey(platform::Key::Enter);

    REQUIRE(JonesUiOptions_RunOptionsScreen(ui, &painter, data) == 1);
    CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX, false));
    CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY, false));
    CHECK(sithModernCamera_GetInvertX());
    CHECK(sithModernCamera_GetInvertY());
}

TEST_CASE("toggling the mouse invert rows on the Controls tab writes and applies them")
{
    SettingsTestContext testContext;
    ConfigTest config;

    StdDisplayEnvironment env;
    StdDisplayInfo info;
    std::vector<StdVideoMode> aModes;
    BuildDisplayEnv(env, info, aModes);

    JonesDisplaySettings display = DefaultDisplaySettings();
    JonesSoundSettings sound{};
    sound.maxSoundVolume = 1.0f;
    JonesControlsConfig controls{};

    sithModernCamera_ResetGlobals();

    JonesUiOptionsData data;
    data.bEnhancedProfile = true;
    data.pDisplayEnv      = &env;
    data.pDisplaySettings = &display;
    data.pSoundSettings   = &sound;
    data.pControlsConfig  = &controls;

    REQUIRE_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));
    REQUIRE_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY));

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);

    // Focus order: Scheme, New, Mouse camera, Keyboard & mouse style, Invert mouse Y axis,
    // Invert mouse X axis, Gamepad style, Invert Y axis, Invert X axis, Rumble, Apply.
    testContext.platform.PushKey(platform::Key::E); // Controls
    for ( int cur = 0; cur < 4; ++cur )
    {
        testContext.platform.PushKey(platform::Key::Down); // Invert mouse Y axis
    }
    testContext.platform.PushKey(platform::Key::Enter); // mouse Y on
    for ( int cur = 0; cur < 6; ++cur )
    {
        testContext.platform.PushKey(platform::Key::Down); // Apply
    }
    testContext.platform.PushKey(platform::Key::Enter);

    REQUIRE(JonesUiOptions_RunOptionsScreen(ui, &painter, data) == 1);
    CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY, false));
    CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));
    CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX));
    CHECK_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY));
    CHECK(sithModernCamera_GetInvertMouseY());
    CHECK_FALSE(sithModernCamera_GetInvertMouseX());

    // The second pass toggles mouse X on and keeps mouse Y from the saved camera state.
    testContext.platform.PushKey(platform::Key::E); // Controls
    for ( int cur = 0; cur < 5; ++cur )
    {
        testContext.platform.PushKey(platform::Key::Down); // Invert mouse X axis
    }
    testContext.platform.PushKey(platform::Key::Enter); // mouse X on
    for ( int cur = 0; cur < 5; ++cur )
    {
        testContext.platform.PushKey(platform::Key::Down); // Apply
    }
    testContext.platform.PushKey(platform::Key::Enter);

    REQUIRE(JonesUiOptions_RunOptionsScreen(ui, &painter, data) == 1);
    CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX, false));
    CHECK(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY, false));
    CHECK(sithModernCamera_GetInvertMouseX());
    CHECK(sithModernCamera_GetInvertMouseY());
}
#endif
