// Added: the logic tests of the Babylon column's Gameplay settings screen and the headless settings wrappers.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesHudDpad.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <sith/Gameplay/sithFasterMoves.h>
#include <sith/Gameplay/sithLadderGrab.h>
#include <sith/Gameplay/sithMoveAssist.h>
#include <sith/Gameplay/sithPushChain.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <sith/Devices/sithControl.h>

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;
}

TEST_CASE("loading a config without the interaction prompt key leaves it absent")
{
    SettingsTestContext testContext;
    ConfigTest config;

    CHECK_FALSE(stdConfig_Contains(JONESHUD_CFG_HUD_INTERACTIONPROMPTS));
    CHECK(JonesHud_LoadInteractionPromptsConfig() == J3D_QOL_VALUE(true, false));
    CHECK_FALSE(stdConfig_Contains(JONESHUD_CFG_HUD_INTERACTIONPROMPTS));

    // A normal run shutdown writes the config; a missing key must stay missing.
    stdConfig_Shutdown();
    stdJSON_Shutdown();
    REQUIRE(stdJSON_Startup());
    REQUIRE(stdConfig_Startup(kConfigPath));
    CHECK_FALSE(stdConfig_Contains(JONESHUD_CFG_HUD_INTERACTIONPROMPTS));
}

TEST_CASE("the d-pad display reads its config key")
{
    SettingsTestContext testContext;
    ConfigTest config;

    const JonesHudDpadMode defaultMode = J3D_QOL_VALUE(JONESHUD_DPADMODE_FADE,
        JONESHUD_DPADMODE_OFF);
    CHECK_FALSE(stdConfig_Contains(JONESHUD_CFG_HUD_DPADDISPLAY));
    CHECK(JonesHudDpad_LoadConfig() == defaultMode);
    CHECK_FALSE(stdConfig_Contains(JONESHUD_CFG_HUD_DPADDISPLAY));

    // A normal run shutdown writes the config; a missing key must stay missing.
    stdConfig_Shutdown();
    stdJSON_Shutdown();
    REQUIRE(stdJSON_Startup());
    REQUIRE(stdConfig_Startup(kConfigPath));
    CHECK_FALSE(stdConfig_Contains(JONESHUD_CFG_HUD_DPADDISPLAY));

    REQUIRE(stdConfig_SetString(JONESHUD_CFG_HUD_DPADDISPLAY, "always"));
    CHECK(JonesHudDpad_LoadConfig() == J3D_QOL_VALUE(JONESHUD_DPADMODE_ALWAYS,
        JONESHUD_DPADMODE_OFF));
    REQUIRE(stdConfig_SetString(JONESHUD_CFG_HUD_DPADDISPLAY, "off"));
    CHECK(JonesHudDpad_LoadConfig() == JONESHUD_DPADMODE_OFF);
    REQUIRE(stdConfig_SetString(JONESHUD_CFG_HUD_DPADDISPLAY, "fade"));
    CHECK(JonesHudDpad_LoadConfig() == J3D_QOL_VALUE(JONESHUD_DPADMODE_FADE,
        JONESHUD_DPADMODE_OFF));
    // An unknown value is the default.
    REQUIRE(stdConfig_SetString(JONESHUD_CFG_HUD_DPADDISPLAY, "sometimes"));
    CHECK(JonesHudDpad_LoadConfig() == defaultMode);

    // Only a change writes the key; Retail/QOL-off remains Off in every case.
    REQUIRE(stdConfig_SetString(JONESHUD_CFG_HUD_DPADDISPLAY, "fade"));
    REQUIRE(JonesHudDpad_LoadConfig() == J3D_QOL_VALUE(JONESHUD_DPADMODE_FADE,
        JONESHUD_DPADMODE_OFF));
    JonesHudDpad_SetMode(J3D_QOL_VALUE(JONESHUD_DPADMODE_FADE, JONESHUD_DPADMODE_FADE));
    char aValue[16] = { 0 };
    stdConfig_GetString(JONESHUD_CFG_HUD_DPADDISPLAY, aValue, sizeof(aValue), "");
    CHECK(std::strcmp(aValue, "fade") == 0);

    JonesHudDpad_SetMode(JONESHUD_DPADMODE_ALWAYS);
    stdConfig_GetString(JONESHUD_CFG_HUD_DPADDISPLAY, aValue, sizeof(aValue), "");
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK(JonesHudDpad_GetMode() == JONESHUD_DPADMODE_ALWAYS);
    CHECK(std::strcmp(aValue, "always") == 0);
#else
    CHECK(JonesHudDpad_GetMode() == JONESHUD_DPADMODE_OFF);
    CHECK(std::strcmp(aValue, "fade") == 0);
#endif
}

TEST_CASE("the d-pad display row reads, writes and is locked in Retail")
{
    SettingsTestContext testContext;
    ConfigTest config;

    REQUIRE(stdConfig_SetString(JONESHUD_CFG_HUD_DPADDISPLAY, "always"));
    const JonesHudDpadMode loaded = JonesHudDpad_LoadConfig();
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK(loaded == JONESHUD_DPADMODE_ALWAYS);
#else
    CHECK(loaded == JONESHUD_DPADMODE_OFF);
#endif

    const JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK(values.dpadDisplay == (std::size_t)JONESHUD_DPADMODE_ALWAYS);
#else
    CHECK(values.dpadDisplay == (std::size_t)JONESHUD_DPADMODE_OFF);
#endif

    JonesUiGameplayLayout layout;
    const babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(true, values, layout);
    REQUIRE(layout.dpadDisplay < screen.widgets.size());
    const babylon::ui::Choice* pChoice =
        std::get_if<babylon::ui::Choice>(&screen.widgets[layout.dpadDisplay]);
    REQUIRE(pChoice != nullptr);
    CHECK(pChoice->text == "D-pad display");
    CHECK(pChoice->enabled);
    REQUIRE(pChoice->options.size() == 3u);
    CHECK(pChoice->options[0] == "Off");
    CHECK(pChoice->options[1] == "Fade");
    CHECK(pChoice->options[2] == "Always");

    // German row and choice labels.
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    const babylon::ui::Screen german = JonesUiGameplay_BuildScreen(true, values, layout);
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    const babylon::ui::Choice* pGerman =
        std::get_if<babylon::ui::Choice>(&german.widgets[layout.dpadDisplay]);
    REQUIRE(pGerman != nullptr);
    CHECK(pGerman->text == "Steuerkreuz-Anzeige");
    REQUIRE(pGerman->options.size() == 3u);
    CHECK(pGerman->options[0] == "Aus");
    CHECK(pGerman->options[1] == "Abdunkeln");
    CHECK(pGerman->options[2] == "Immer");

    // Retail hides it and reports Off whatever the file says.
    const JonesUiGameplayValues retailValues = JonesUiGameplay_LoadValues(false);
    CHECK(retailValues.dpadDisplay == (std::size_t)JONESHUD_DPADMODE_OFF);
    JonesUiGameplayLayout retailLayout;
    const babylon::ui::Screen retail = JonesUiGameplay_BuildScreen(false, retailValues,
        retailLayout);
    REQUIRE(retailLayout.dpadDisplay < retail.widgets.size());
    const babylon::ui::Choice* pRetail =
        std::get_if<babylon::ui::Choice>(&retail.widgets[retailLayout.dpadDisplay]);
    REQUIRE(pRetail != nullptr);
    CHECK_FALSE(pRetail->enabled);

    // Applying the row writes the key and changes the mode at once.
    JonesUiGameplayValues changed = values;
    changed.dpadDisplay = (std::size_t)JONESHUD_DPADMODE_OFF;
    static_cast<void>(JonesUiGameplay_Apply(changed, true));
    CHECK(JonesHudDpad_GetMode() == J3D_QOL_VALUE(JONESHUD_DPADMODE_OFF,
        JONESHUD_DPADMODE_OFF));
    char aValue[16] = { 0 };
    stdConfig_GetString(JONESHUD_CFG_HUD_DPADDISPLAY, aValue, sizeof(aValue), "");
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK(std::strcmp(aValue, "off") == 0);
#else
    CHECK(std::strcmp(aValue, "always") == 0);
#endif
}

TEST_CASE("the weapon wheel rows read, write and are locked in Retail")
{
    SettingsTestContext testContext;
    ConfigTest config;

    const bool bDefaultOn = J3D_QOL_VALUE(true, false);
    CHECK_FALSE(stdConfig_Contains(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL));
    CHECK_FALSE(stdConfig_Contains(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION));
    JonesWeaponWheelGame_LoadConfig();
    CHECK(JonesWeaponWheelGame_IsEnabled() == bDefaultOn);
    CHECK(JonesWeaponWheelGame_IsSlowMotionEnabled() == bDefaultOn);
    CHECK_FALSE(stdConfig_Contains(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL));
    CHECK_FALSE(stdConfig_Contains(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION));

    REQUIRE(stdConfig_SetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, false));
    REQUIRE(stdConfig_SetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, false));
    JonesWeaponWheelGame_LoadConfig();
    CHECK_FALSE(JonesWeaponWheelGame_IsEnabled());
    CHECK_FALSE(JonesWeaponWheelGame_IsSlowMotionEnabled());

    REQUIRE(stdConfig_SetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, true));
    REQUIRE(stdConfig_SetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, true));
    JonesWeaponWheelGame_LoadConfig();
    CHECK(JonesWeaponWheelGame_IsEnabled() == bDefaultOn);
    CHECK(JonesWeaponWheelGame_IsSlowMotionEnabled() == bDefaultOn);

    const JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
    CHECK(values.bWeaponWheel == bDefaultOn);
    CHECK(values.bWeaponWheelSlowMotion == bDefaultOn);

    JonesUiGameplayLayout layout;
    const babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(true, values, layout);
    REQUIRE(layout.weaponWheel < screen.widgets.size());
    REQUIRE(layout.weaponWheelSlowMotion < screen.widgets.size());
    const babylon::ui::Toggle* pWheel =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.weaponWheel]);
    const babylon::ui::Toggle* pSlow =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.weaponWheelSlowMotion]);
    REQUIRE(pWheel != nullptr);
    REQUIRE(pSlow != nullptr);
    CHECK(pWheel->text == "Weapon wheel");
    CHECK(pSlow->text == "Weapon wheel slow motion");
    CHECK(pWheel->enabled);
    CHECK(pSlow->enabled);
    CHECK(pWheel->value == bDefaultOn);
    CHECK(pSlow->value == bDefaultOn);

    JonesUiText_SetLanguage(JonesUiLanguage::German);
    const babylon::ui::Screen german = JonesUiGameplay_BuildScreen(true, values, layout);
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    const babylon::ui::Toggle* pGermanWheel =
        std::get_if<babylon::ui::Toggle>(&german.widgets[layout.weaponWheel]);
    const babylon::ui::Toggle* pGermanSlow =
        std::get_if<babylon::ui::Toggle>(&german.widgets[layout.weaponWheelSlowMotion]);
    REQUIRE(pGermanWheel != nullptr);
    REQUIRE(pGermanSlow != nullptr);
    CHECK(pGermanWheel->text == "Waffenrad");
    CHECK(pGermanSlow->text == "Zeitlupe im Waffenrad");

    // Retail hides both and reports off.
    const JonesUiGameplayValues retailValues = JonesUiGameplay_LoadValues(false);
    CHECK_FALSE(retailValues.bWeaponWheel);
    CHECK_FALSE(retailValues.bWeaponWheelSlowMotion);
    JonesUiGameplayLayout retailLayout;
    const babylon::ui::Screen retail = JonesUiGameplay_BuildScreen(false, retailValues,
        retailLayout);
    REQUIRE(retailLayout.weaponWheel < retail.widgets.size());
    REQUIRE(retailLayout.weaponWheelSlowMotion < retail.widgets.size());
    const babylon::ui::Toggle* pRetailWheel =
        std::get_if<babylon::ui::Toggle>(&retail.widgets[retailLayout.weaponWheel]);
    const babylon::ui::Toggle* pRetailSlow =
        std::get_if<babylon::ui::Toggle>(&retail.widgets[retailLayout.weaponWheelSlowMotion]);
    REQUIRE(pRetailWheel != nullptr);
    REQUIRE(pRetailSlow != nullptr);
    CHECK_FALSE(pRetailWheel->enabled);
    CHECK_FALSE(pRetailSlow->enabled);

    // Applying the rows changes the running state at once and writes the keys when QOL is on.
    JonesUiGameplayValues changed = values;
    changed.bWeaponWheel = false;
    changed.bWeaponWheelSlowMotion = false;
    static_cast<void>(JonesUiGameplay_Apply(changed, true));
    CHECK_FALSE(JonesWeaponWheelGame_IsEnabled());
    CHECK_FALSE(JonesWeaponWheelGame_IsSlowMotionEnabled());
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK_FALSE(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, true));
    CHECK_FALSE(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, true));
#else
    // A non-QOL build locks the wheel off and leaves the stored keys alone.
    CHECK(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, false));
    CHECK(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, false));
#endif
    static_cast<void>(JonesUiGameplay_Apply(values, false));
    CHECK_FALSE(JonesWeaponWheelGame_IsEnabled());
    CHECK_FALSE(JonesWeaponWheelGame_IsSlowMotionEnabled());
}

TEST_CASE("quick whip reads its config key")
{
    SettingsTestContext testContext;
    ConfigTest config;

    CHECK_FALSE(stdConfig_Contains(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP));
    sithWeapon_Open();
    CHECK(sithWeapon_IsQuickWhipEnabled() == J3D_QOL_VALUE(true, false));
    CHECK(stdConfig_Contains(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP));
    CHECK(stdConfig_GetBool(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP, false)
        == (J3D_QOL_VALUE(true, false) != 0));

    REQUIRE(stdConfig_SetBool(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP, false));
    sithWeapon_Open();
    CHECK_FALSE(sithWeapon_IsQuickWhipEnabled());

    REQUIRE(stdConfig_SetBool(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP, true));
    sithWeapon_Open();
    CHECK(sithWeapon_IsQuickWhipEnabled() == (J3D_QOL_VALUE(true, false) != 0));
}

TEST_CASE("the simulation tick row is an Enhanced toggle that starts on")
{
    SettingsTestContext testContext;
    ConfigTest config;

    // A missing key is on in an Enhanced build (50 Hz) and always off in the Retail profile.
    // A QOL-off build has no Enhanced default, so the key missing stays Off there too.
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK(JonesUiGameplay_LoadValues(true).bFixedTick);
#else
    CHECK_FALSE(JonesUiGameplay_LoadValues(true).bFixedTick);
#endif
    CHECK_FALSE(JonesUiGameplay_LoadValues(false).bFixedTick);

    REQUIRE(stdConfig_SetInt(JONESFIXEDTICK_CFG_ENGINE_SIM_FIXEDTICK, 0));
    CHECK_FALSE(JonesUiGameplay_LoadValues(true).bFixedTick);

    REQUIRE(stdConfig_SetInt(JONESFIXEDTICK_CFG_ENGINE_SIM_FIXEDTICK, 50));
    CHECK(JonesUiGameplay_LoadValues(true).bFixedTick);

    // An old 30/60/120 from an earlier build reads as on.
    REQUIRE(stdConfig_SetInt(JONESFIXEDTICK_CFG_ENGINE_SIM_FIXEDTICK, 60));
    CHECK(JonesUiGameplay_LoadValues(true).bFixedTick);

    const JonesUiGameplayValues values;
    JonesUiGameplayLayout layout;
    const babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(true, values, layout);
    REQUIRE(layout.fixedTick < screen.widgets.size());
    const babylon::ui::Toggle* pToggle =
        std::get_if<babylon::ui::Toggle>(&screen.widgets[layout.fixedTick]);
    REQUIRE(pToggle != nullptr);
    CHECK(pToggle->text == "Simulation tick");
    CHECK(pToggle->enabled);

    JonesUiGameplayLayout retailLayout;
    const babylon::ui::Screen retail =
        JonesUiGameplay_BuildScreen(false, values, retailLayout);
    REQUIRE(retailLayout.fixedTick < retail.widgets.size());
    const babylon::ui::Toggle* pRetailToggle =
        std::get_if<babylon::ui::Toggle>(&retail.widgets[retailLayout.fixedTick]);
    REQUIRE(pRetailToggle != nullptr);
    CHECK_FALSE(pRetailToggle->enabled);
}

TEST_CASE("the menu language row reads and writes ui.language")
{
    SettingsTestContext testContext;
    ConfigTest config;

    // A missing key is Automatic; the stored values are the choices in order, and an unknown
    // value reads as Automatic like JonesUiText_ApplyConfig treats it.
    CHECK(JonesUiGameplay_LoadValues(true).menuLanguage == 0u);
    REQUIRE(stdConfig_SetString(JONESCONFIG_CFG_UI_LANGUAGE, "de"));
    CHECK(JonesUiGameplay_LoadValues(true).menuLanguage == 2u);
    REQUIRE(stdConfig_SetString(JONESCONFIG_CFG_UI_LANGUAGE, "en"));
    CHECK(JonesUiGameplay_LoadValues(true).menuLanguage == 1u);
    REQUIRE(stdConfig_SetString(JONESCONFIG_CFG_UI_LANGUAGE, "deutsch"));
    CHECK(JonesUiGameplay_LoadValues(true).menuLanguage == 0u);

    REQUIRE(stdConfig_SetString(JONESCONFIG_CFG_UI_LANGUAGE, "en"));
    const JonesUiGameplayValues values = JonesUiGameplay_LoadValues(true);
    JonesUiGameplayLayout layout;
    const babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(true, values, layout);
    REQUIRE(layout.menuLanguage < screen.widgets.size());
    const babylon::ui::Choice* pChoice =
        std::get_if<babylon::ui::Choice>(&screen.widgets[layout.menuLanguage]);
    REQUIRE(pChoice != nullptr);
    CHECK(pChoice->text == "Menu language");
    CHECK(pChoice->enabled);
    CHECK(pChoice->selected == 1u);
    REQUIRE(pChoice->options.size() == 3u);
    CHECK(pChoice->options[0] == "Automatic");
    CHECK(pChoice->options[1] == "English");
    CHECK(pChoice->options[2] == "Deutsch");

    // With German menus active the row's label and the Automatic choice are translated; the two
    // language names stay in their own language.
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    const babylon::ui::Screen germanScreen = JonesUiGameplay_BuildScreen(true, values, layout);
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    REQUIRE(layout.menuLanguage < germanScreen.widgets.size());
    const babylon::ui::Choice* pGerman = std::get_if<babylon::ui::Choice>(
        &germanScreen.widgets[layout.menuLanguage]);
    REQUIRE(pGerman != nullptr);
    CHECK(pGerman->text == "Men\xC3\xBC" "sprache");
    REQUIRE(pGerman->options.size() == 3u);
    CHECK(pGerman->options[0] == "Automatisch");
    CHECK(pGerman->options[1] == "English");
    CHECK(pGerman->options[2] == "Deutsch");
}

TEST_CASE("the gameplay screen OK writes the original options and the enhancements")
{
    SettingsTestContext testContext;
    ConfigTest config;

    sithVoice_ShowText(0);
    sithOverlayMap_SetShowHints(0);
    sithOverlayMap_EnableMapRotation(0);
    sithSetGameDifficulty(0);
    sithControl_g_controlOptions = 0x04;
    sithControl_SetModernControlStyle(true);
    const char* pDefaultRunKey = J3D_QOL_VALUE(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN,
        SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN);
    JonesReticle_Enable(false);
    sithWeapon_EnableBloodSplatter(false);
    sithWeapon_SetQuickWhipEnabled(true);
    sithMoveAssist_LoadConfig(); // Added: the missing key starts at the build default
    sithLadderGrab_LoadConfig();
    sithPushChain_LoadConfig();
    sithFasterMoves_LoadConfig();

    // The simulation tick row reads the stored Off; Enter turns it on, which writes 50 Hz.
    REQUIRE(stdConfig_SetInt(JONESFIXEDTICK_CFG_ENGINE_SIM_FIXEDTICK, 0));
    CHECK_FALSE(JonesUiGameplay_LoadValues(true).bFixedTick);

    REQUIRE(stdConfig_SetBool(SITHVOICE_CFG_GAMEPLAY_SHOWTEXT, false));
    REQUIRE(stdConfig_SetBool(SITHOVERLAYMAP_CFG_GAMEPLAY_SHOWHINTS, false));
    REQUIRE(stdConfig_SetBool(SITHOVERLAYMAP_CFG_GAMEPLAY_MAPROTATION, false));
    REQUIRE(stdConfig_SetInt(SITH_CFG_GAMEPLAY_DIFFICULTY, 0));
    REQUIRE(stdConfig_SetBool(pDefaultRunKey, false));
    REQUIRE(stdConfig_SetBool(SITHWEAPON_CFG_ENGINERENDERER_VFX_WEAPONFIREFLASH_ENABLED, true));
    REQUIRE(stdConfig_SetBool(SITHMATERIAL_CFG_CNDWORLDMATERIALS_LOADEXTERNAL, true));
    REQUIRE(stdConfig_SetBool(SITHPUPPET_CFG_CNDWORLDKEYFRAMES_LOADEXTERNAL, true));
    REQUIRE(stdConfig_SetBool(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP, true));
    REQUIRE(JonesHudDpad_LoadConfig() == J3D_QOL_VALUE(JONESHUD_DPADMODE_FADE,
        JONESHUD_DPADMODE_OFF));
    CHECK_FALSE(stdConfig_Contains(JONESHUD_CFG_HUD_DPADDISPLAY));
    REQUIRE(stdConfig_SetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, true));
    REQUIRE(stdConfig_SetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, true));
    JonesWeaponWheelGame_LoadConfig();

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);

    // 0 show text, 1 show hints, 2 rotate map, 3 difficulty, 4 default to run, 5 reticle,
    // 6 blood, 7 profile (disabled), 8 profile note, 9 enhancements heading,
    // 10 interaction prompts, 11 D-pad display, 12 weapon wheel, 13 weapon wheel slow motion,
    // 14 quick whip, 15 easier climbing, 16 auto-grab ladders, 17 keep pushing blocks,
    // 18 faster moves, 19 fire flash, 20 external materials, 21 external keyframes,
    // 22 simulation tick, 23 menu language, 24 OK, 25 back.
    testContext.platform.PushKey(platform::Key::Enter); // show text on
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // show hints on
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // rotate map on
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Right); // difficulty 0 -> 1
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // default to run on
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // reticle on
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // blood on
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // interaction prompts off
    testContext.platform.PushKey(platform::Key::Down);  // D-pad display
    testContext.platform.PushKey(platform::Key::Right); // Fade -> Always
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // weapon wheel off
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // weapon wheel slow motion off
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // quick whip off
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // easier climbing off
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // auto-grab ladders off
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // keep pushing blocks off
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // faster moves off
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // fire flash off
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // external materials off
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // external keyframes off
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // simulation tick off -> on
    testContext.platform.PushKey(platform::Key::Down);  // menu language (left on Automatic)
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter); // OK

    REQUIRE(JonesUiGameplay_RunGameplayScreen(ui, &painter, true) == 1);

    CHECK(sithVoice_GetShowText() == 1);
    CHECK(stdConfig_GetBool(SITHVOICE_CFG_GAMEPLAY_SHOWTEXT, false));
    CHECK(sithOverlayMap_GetShowHints() == 1);
    CHECK(stdConfig_GetBool(SITHOVERLAYMAP_CFG_GAMEPLAY_SHOWHINTS, false));
    CHECK(sithOverlayMap_GetMapRotation() == 1);
    CHECK(stdConfig_GetBool(SITHOVERLAYMAP_CFG_GAMEPLAY_MAPROTATION, false));
    CHECK(sithGetGameDifficulty() == 1);
    CHECK(stdConfig_GetInt(SITH_CFG_GAMEPLAY_DIFFICULTY, -1) == 1);
    CHECK((sithControl_g_controlOptions & 0x02) != 0);
    CHECK(stdConfig_GetBool(pDefaultRunKey, false));
    CHECK(JonesReticle_IsEnabled());
    CHECK(sithWeapon_IsBloodSplatterEnabled());
    CHECK_FALSE(JonesHud_IsInteractionPromptsEnabled());
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK(JonesHudDpad_GetMode() == JONESHUD_DPADMODE_ALWAYS);
    char aDpad[16] = { 0 };
    stdConfig_GetString(JONESHUD_CFG_HUD_DPADDISPLAY, aDpad, sizeof(aDpad), "");
    CHECK(std::strcmp(aDpad, "always") == 0);
#else
    CHECK(JonesHudDpad_GetMode() == JONESHUD_DPADMODE_OFF);
    CHECK_FALSE(stdConfig_Contains(JONESHUD_CFG_HUD_DPADDISPLAY));
#endif
    CHECK_FALSE(JonesWeaponWheelGame_IsEnabled());
    CHECK_FALSE(JonesWeaponWheelGame_IsSlowMotionEnabled());
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK_FALSE(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, true));
    CHECK_FALSE(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, true));
#else
    CHECK(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, false));
    CHECK(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, false));
#endif
    CHECK_FALSE(sithWeapon_IsQuickWhipEnabled());
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK_FALSE(stdConfig_GetBool(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP, true));
#else
    // The non-QOL weapon ignores the toggle, so the row was loaded off and Enter turned the
    // stored value on; this build only exercises the write path.
    CHECK(stdConfig_GetBool(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP, false));
#endif
    CHECK_FALSE(sithMoveAssist_IsEnabled());
    CHECK_FALSE(stdConfig_GetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, false));
    CHECK_FALSE(sithLadderGrab_IsEnabled());
    CHECK_FALSE(stdConfig_GetBool(SITHLADDERGRAB_CFG_GAMEPLAY_AUTOGRABLADDERS, false));
    CHECK_FALSE(sithPushChain_IsEnabled());
    CHECK_FALSE(stdConfig_GetBool(SITHPUSHCHAIN_CFG_GAMEPLAY_KEEPPUSHING, false));
    CHECK_FALSE(sithFasterMoves_IsEnabled());
    CHECK_FALSE(stdConfig_GetBool(SITHFASTERMOVES_CFG_GAMEPLAY_FASTERMOVES, false));
    CHECK_FALSE(stdConfig_GetBool(SITHWEAPON_CFG_ENGINERENDERER_VFX_WEAPONFIREFLASH_ENABLED, true));
    CHECK_FALSE(stdConfig_GetBool(SITHMATERIAL_CFG_CNDWORLDMATERIALS_LOADEXTERNAL, true));
    CHECK_FALSE(stdConfig_GetBool(SITHPUPPET_CFG_CNDWORLDKEYFRAMES_LOADEXTERNAL, true));
    CHECK(stdConfig_GetInt(JONESFIXEDTICK_CFG_ENGINE_SIM_FIXEDTICK, -1) == 50);

    // The Menu language row was left on Automatic, so OK stores "auto".
    char aMenuLanguage[16] = { 0 };
    stdConfig_GetString(JONESCONFIG_CFG_UI_LANGUAGE, aMenuLanguage, sizeof(aMenuLanguage), "");
    CHECK(std::strcmp(aMenuLanguage, "auto") == 0);

    // The profile is fixed by the build and written nowhere.
    CHECK_FALSE(stdConfig_Contains("game.profile"));
}

TEST_CASE("the gameplay screen back writes nothing")
{
    SettingsTestContext testContext;
    ConfigTest config;

    sithVoice_ShowText(0);
    sithOverlayMap_SetShowHints(0);
    sithOverlayMap_EnableMapRotation(0);
    sithSetGameDifficulty(0);
    sithControl_g_controlOptions = 0x04;
    sithControl_SetModernControlStyle(true);
    const char* pDefaultRunKey = J3D_QOL_VALUE(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN,
        SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN);
    JonesReticle_Enable(false);
    sithWeapon_EnableBloodSplatter(false);

    REQUIRE(stdConfig_SetBool(SITHVOICE_CFG_GAMEPLAY_SHOWTEXT, false));
    REQUIRE(stdConfig_SetBool(SITHOVERLAYMAP_CFG_GAMEPLAY_SHOWHINTS, false));
    REQUIRE(stdConfig_SetBool(SITHOVERLAYMAP_CFG_GAMEPLAY_MAPROTATION, false));
    REQUIRE(stdConfig_SetInt(SITH_CFG_GAMEPLAY_DIFFICULTY, 0));
    REQUIRE(stdConfig_SetBool(pDefaultRunKey, false));
    REQUIRE(stdConfig_SetBool(SITHWEAPON_CFG_ENGINERENDERER_VFX_WEAPONFIREFLASH_ENABLED, true));
    REQUIRE(stdConfig_SetBool(SITHMATERIAL_CFG_CNDWORLDMATERIALS_LOADEXTERNAL, true));
    REQUIRE(stdConfig_SetBool(SITHPUPPET_CFG_CNDWORLDKEYFRAMES_LOADEXTERNAL, true));

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);

    testContext.platform.PushKey(platform::Key::Enter); // show text on in the screen only
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Right); // difficulty 0 -> 1 in the screen only
    testContext.platform.PushKey(platform::Key::Escape);

    REQUIRE(JonesUiGameplay_RunGameplayScreen(ui, &painter, true) == 2);

    CHECK(sithVoice_GetShowText() == 0);
    CHECK_FALSE(stdConfig_GetBool(SITHVOICE_CFG_GAMEPLAY_SHOWTEXT, true));
    CHECK(sithOverlayMap_GetShowHints() == 0);
    CHECK_FALSE(stdConfig_GetBool(SITHOVERLAYMAP_CFG_GAMEPLAY_SHOWHINTS, true));
    CHECK(sithOverlayMap_GetMapRotation() == 0);
    CHECK_FALSE(stdConfig_GetBool(SITHOVERLAYMAP_CFG_GAMEPLAY_MAPROTATION, true));
    CHECK(sithGetGameDifficulty() == 0);
    CHECK(stdConfig_GetInt(SITH_CFG_GAMEPLAY_DIFFICULTY, -1) == 0);
    CHECK((sithControl_g_controlOptions & 0x02) == 0);
    CHECK_FALSE(stdConfig_GetBool(pDefaultRunKey, true));
    CHECK_FALSE(JonesReticle_IsEnabled());
    CHECK_FALSE(sithWeapon_IsBloodSplatterEnabled());
    CHECK(stdConfig_GetBool(SITHWEAPON_CFG_ENGINERENDERER_VFX_WEAPONFIREFLASH_ENABLED, false));
    CHECK(stdConfig_GetBool(SITHMATERIAL_CFG_CNDWORLDMATERIALS_LOADEXTERNAL, false));
    CHECK(stdConfig_GetBool(SITHPUPPET_CFG_CNDWORLDKEYFRAMES_LOADEXTERNAL, false));
    CHECK_FALSE(stdConfig_Contains(JONESCONFIG_CFG_UI_LANGUAGE));
}

TEST_CASE("the retail profile disables the enhancements and writes them off")
{
    SettingsTestContext testContext;
    ConfigTest config;

    sithVoice_ShowText(0);
    sithOverlayMap_SetShowHints(0);
    sithOverlayMap_EnableMapRotation(0);
    sithSetGameDifficulty(0);
    sithControl_g_controlOptions = 0x04;

    REQUIRE(stdConfig_SetBool(SITHWEAPON_CFG_ENGINERENDERER_VFX_WEAPONFIREFLASH_ENABLED, true));
    REQUIRE(stdConfig_SetBool(SITHMATERIAL_CFG_CNDWORLDMATERIALS_LOADEXTERNAL, true));
    REQUIRE(stdConfig_SetBool(SITHPUPPET_CFG_CNDWORLDKEYFRAMES_LOADEXTERNAL, true));
    REQUIRE(stdConfig_SetBool(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP, true));
    sithWeapon_SetQuickWhipEnabled(true);
    REQUIRE(stdConfig_SetString(JONESHUD_CFG_HUD_DPADDISPLAY, "always"));
    static_cast<void>(JonesHudDpad_LoadConfig());
    REQUIRE(stdConfig_SetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, true));
    REQUIRE(stdConfig_SetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, true));
    JonesWeaponWheelGame_LoadConfig();

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);

    // Up from the first row wraps to back, then OK. The disabled enhancement rows are skipped.
    testContext.platform.PushKey(platform::Key::Up);
    testContext.platform.PushKey(platform::Key::Up);
    testContext.platform.PushKey(platform::Key::Enter);

    REQUIRE(JonesUiGameplay_RunGameplayScreen(ui, &painter, false) == 1);

    CHECK_FALSE(JonesHud_IsInteractionPromptsEnabled());
    CHECK(JonesHudDpad_GetMode() == JONESHUD_DPADMODE_OFF);
    {
        char aDpad[16] = { 0 };
        stdConfig_GetString(JONESHUD_CFG_HUD_DPADDISPLAY, aDpad, sizeof(aDpad), "");
#ifdef J3D_QOL_IMPROVEMENTS
        CHECK(std::strcmp(aDpad, "off") == 0);
#else
        CHECK(std::strcmp(aDpad, "always") == 0);
#endif
    }
    CHECK_FALSE(JonesWeaponWheelGame_IsEnabled());
    CHECK_FALSE(JonesWeaponWheelGame_IsSlowMotionEnabled());
#ifdef J3D_QOL_IMPROVEMENTS
    CHECK_FALSE(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, true));
    CHECK_FALSE(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, true));
#else
    CHECK(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL, false));
    CHECK(stdConfig_GetBool(JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION, false));
#endif
    CHECK_FALSE(sithWeapon_IsQuickWhipEnabled());
    CHECK_FALSE(stdConfig_GetBool(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP, true));
    CHECK_FALSE(stdConfig_GetBool(SITHWEAPON_CFG_ENGINERENDERER_VFX_WEAPONFIREFLASH_ENABLED, true));
    CHECK_FALSE(stdConfig_GetBool(SITHMATERIAL_CFG_CNDWORLDMATERIALS_LOADEXTERNAL, true));
    CHECK_FALSE(stdConfig_GetBool(SITHPUPPET_CFG_CNDWORLDKEYFRAMES_LOADEXTERNAL, true));
    CHECK(stdConfig_GetInt(JONESFIXEDTICK_CFG_ENGINE_SIM_FIXEDTICK, -1) == 0);
    // The original options still work under Retail.
    CHECK(stdConfig_Contains(SITHVOICE_CFG_GAMEPLAY_SHOWTEXT));
    // The profile row is fixed by the build and writes no key in either direction.
    CHECK_FALSE(stdConfig_Contains("game.profile"));
}

TEST_CASE("the headless settings wrappers answer the Null stub values")
{
    SettingsTestContext testContext;

    StdDisplayEnvironment env;
    StdDisplayInfo info;
    std::vector<StdVideoMode> aModes;
    BuildDisplayEnv(env, info, aModes);

    const JonesDisplaySettings displayBefore = DefaultDisplaySettings();
    JonesDisplaySettings displaySettings = displayBefore;
    CHECK(jonesConfig_ShowDisplaySettingsDialog(nullptr, &env, &displaySettings) == 2);
    CHECK(displaySettings.videoModeNum == displayBefore.videoModeNum);
    CHECK(displaySettings.width == displayBefore.width);
    CHECK(displaySettings.height == displayBefore.height);

    const JonesSoundSettings soundBefore = { 0.5f, 1, 1 };
    JonesSoundSettings soundSettings = soundBefore;
    CHECK(jonesConfig_ShowSoundSettingsDialog(nullptr, &soundSettings) == 2);
    CHECK(soundSettings.maxSoundVolume == soundBefore.maxSoundVolume);
    CHECK(soundSettings.b3DHWSupport == soundBefore.b3DHWSupport);
    CHECK(soundSettings.bReverseSound == soundBefore.bReverseSound);

    CHECK(jonesConfig_ShowGamePlayOptions(nullptr) == 2);
}
