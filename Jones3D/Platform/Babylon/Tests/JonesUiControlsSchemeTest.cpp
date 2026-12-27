// Added: tests of the Controls tab's link between the scheme picker, the keyboard and mouse
// style row and the new-install Modern default (ADR-0029, 2026-12-26).
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <babylon/cvars/Registry.h>
#include <babylon/files/FileSystem.h>
#include <babylon/files/SdlFileSystem.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/Keys.h>
#include <babylon/platform/NullPlatform.h>
#include <babylon/platform/Platform.h>
#include <babylon/platform/Window.h>
#include <babylon/time/NullClock.h>
#include <babylon/ui/NullPainter.h>
#include <babylon/ui/Ui.h>

#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesUiControls.h>
#include <Jones3D/Platform/Babylon/JonesUiOptions.h>
#include <Jones3D/types.h>

#include <sith/Devices/sithControl.h>
#include <sith/Main/sithMain.h>

#include <std/Babylon/stdBabylon.h>
#include <std/General/std.h>
#include <std/General/stdConfig.h>

namespace
{
    using namespace babylon;

    int J3DAPI TestPrint(const char* pFormat, ...)
    {
        (void)pFormat;
        return 0;
    }

    tHostServices g_hostServices;

    void SetupHostServices()
    {
        std::memset(&g_hostServices, 0, sizeof(g_hostServices));
        g_hostServices.pStatusPrint  = TestPrint;
        g_hostServices.pMessagePrint = TestPrint;
        g_hostServices.pWarningPrint = TestPrint;
        g_hostServices.pErrorPrint   = TestPrint;
        g_hostServices.pDebugPrint   = TestPrint;
        g_hostServices.pMalloc       = malloc;
        g_hostServices.pFree         = free;
        g_hostServices.pRealloc      = realloc;
        g_hostServices.pFileOpen     = stdFileOpen;
        g_hostServices.pFileClose    = stdFileClose;
        g_hostServices.pFileRead     = stdFileRead;
        g_hostServices.pFileGets     = stdFileGets;
        g_hostServices.pFileWrite    = stdFileWrite;
        g_hostServices.pFileEOF      = stdFileEof;
        g_hostServices.pFileTell     = stdFileTell;
        g_hostServices.pFileSeek     = stdFileSeek;
        g_hostServices.pFileSize     = stdFileSize;
        g_hostServices.pFilePrintf   = stdFilePrintf;
        g_hostServices.pFileGetws    = stdFileGetws;

        std_g_pHS  = &g_hostServices;
        sith_g_pHS = &g_hostServices;
    }

    bool J3DAPI ConfigFallbackHasStarted(void)
    {
        return true;
    }

    int J3DAPI ConfigFallbackGetInt(const char* pKey, int defaultValue)
    {
        (void)pKey;
        return defaultValue;
    }

    float J3DAPI ConfigFallbackGetFloat(const char* pKey, float defaultValue)
    {
        (void)pKey;
        return defaultValue;
    }

    int J3DAPI ConfigFallbackGetStr(const char* pKey, char* pDstStr, size_t size,
        const char* pDefaultValue)
    {
        (void)pKey;
        if ( pDstStr && size )
        {
            std::snprintf(pDstStr, size, "%s", pDefaultValue ? pDefaultValue : "");
        }
        return 0;
    }

    // Delivers one event per modal frame, like the other Controls tests.
    class ScriptedPlatform final : public platform::Platform
    {
    public:
        std::unique_ptr<platform::Window> createWindow(const platform::WindowDesc&) override
        {
            return nullptr;
        }

        std::optional<platform::Event> pollEvent() override
        {
            if ( m_delivering )
            {
                m_delivering = false;
                return std::nullopt;
            }

            if ( m_events.empty() )
            {
                if ( ++m_emptyPolls > 300 )
                {
                    m_emptyPolls = 0;
                    return platform::Event{ platform::QuitRequested{} };
                }
                return std::nullopt;
            }

            m_emptyPolls = 0;
            m_delivering = true;
            platform::Event event = m_events.front();
            m_events.pop_front();
            return event;
        }

        bool showMessageBox(std::string_view, std::string_view) override
        {
            return false;
        }

        std::optional<std::size_t> askChoice(std::string_view, std::string_view,
            std::span<const std::string_view>) override
        {
            return std::nullopt;
        }

        platform::PathChoice chooseFolder(std::string_view, std::string_view) override
        {
            return {};
        }

        platform::PathChoice chooseFile(std::string_view, std::string_view,
            std::span<const platform::FileFilter>) override
        {
            return {};
        }

        bool rumbleGamepad(platform::GamepadId, float, float, std::uint32_t) override
        {
            return false;
        }

        void PushKey(platform::Key key)
        {
            m_events.push_back(platform::Event{ platform::KeyChanged{ 1, key, true, false } });
            m_events.push_back(platform::Event{ platform::KeyChanged{ 1, key, false, false } });
        }

    private:
        std::deque<platform::Event> m_events;
        bool m_delivering = false;
        int m_emptyPolls  = 0;
    };

    // One temp key-sets directory, config file and Babylon context for a case.
    class SchemeStyleTestContext
    {
    public:
        ScriptedPlatform platform;
        platform::NullPlatform scriptPlatform;
        time::NullClock clock;
        time::NullClock virtualClock;
        std::unique_ptr<files::FileSystem> pFileSystem;
        cvars::Registry cvars;
        StdBabylonContext context{};
        std::filesystem::path tempDir;
        std::filesystem::path configPath;
        std::string keysetsDir;
        std::string installPath;

        SchemeStyleTestContext()
        {
            std::error_code error;
            tempDir = std::filesystem::temp_directory_path(error);
            REQUIRE_FALSE(error);
            tempDir /= "jones3d-ui-scheme-style-" + std::to_string((unsigned)std::rand());
            std::filesystem::remove_all(tempDir, error);
            std::filesystem::create_directories(tempDir / "keysets", error);

            installPath = tempDir.string();
            keysetsDir  = (tempDir / "keysets").string();
            configPath  = tempDir / "Jones.cfg";

            pFileSystem = files::createSdlFileSystem();
            context.pClock          = &clock;
            context.pVirtualClock   = &virtualClock;
            context.pFileSystem     = pFileSystem.get();
            context.pPlatform       = &platform;
            context.pScriptPlatform = nullptr;
            context.pWindow         = nullptr;
            context.pCvars          = &cvars;
            context.pRenderDevice   = nullptr;
            context.pAudioDevice    = nullptr;

            stdBabylon_SetContext(&context);
            SetupHostServices();

            const StdConfigFallback fallback = {
                ConfigFallbackHasStarted, ConfigFallbackGetInt, ConfigFallbackGetFloat,
                ConfigFallbackGetStr,
            };
            stdConfig_SetFallback(&fallback);

            stdStartup(&g_hostServices);
            REQUIRE(stdConfig_Startup(configPath.string().c_str()));
            REQUIRE(stdConfig_SetString(SITH_CFG_INSTALLPATH, installPath.c_str()));

            jonesConfig_Shutdown();
        }

        ~SchemeStyleTestContext()
        {
            if ( sithControl_IsOpen() )
            {
                static_cast<void>(sithControl_Close());
            }
            jonesConfig_Shutdown();
            sithControl_Shutdown();
            sithControl_ResetGlobals();

            if ( stdConfig_HasStarted() )
            {
                stdConfig_Shutdown();
            }
            stdShutdown();

            stdBabylon_SetContext(nullptr);
            std_g_pHS  = nullptr;
            sith_g_pHS = nullptr;
            pFileSystem.reset();

            std::error_code error;
            std::filesystem::remove_all(tempDir, error);
        }

        SchemeStyleTestContext(const SchemeStyleTestContext&) = delete;
        SchemeStyleTestContext& operator=(const SchemeStyleTestContext&) = delete;

        void StartControls()
        {
            REQUIRE(sithControl_Startup(0) == 0);
            REQUIRE(sithControl_Open() == 1);
        }
    };

    bool LoadConfig(JonesControlsConfig& config)
    {
        return JonesControlSchemes_LoadAllSchemes(&config) == 1;
    }

    std::size_t ChoiceIndex(const ui::Ui& ui, ui::ScreenId screen, std::size_t index)
    {
        const std::optional<ui::WidgetValue> value = ui.widgetValue(screen, index);
        REQUIRE(value.has_value());
        REQUIRE(std::holds_alternative<std::int64_t>(*value));
        return (std::size_t)std::get<std::int64_t>(*value);
    }

    void DispatchControlEvents(ui::Ui& ui, ui::ScreenId screen,
        const JonesUiControlsLayout& layout, JonesUiControlsModel& model)
    {
        while ( const std::optional<ui::UiEvent> event = ui.pollEvent() )
        {
            if ( const ui::ValueChanged* pChanged = std::get_if<ui::ValueChanged>(&*event) )
            {
                if ( pChanged->screen == screen )
                {
                    JonesUiControls_ReadValues(ui, screen, layout, model);
                }
            }
        }
    }

    void TapControlKey(ui::Ui& ui, ui::ScreenId screen, const JonesUiControlsLayout& layout,
        JonesUiControlsModel& model, platform::Key key)
    {
        ui.handleEvent(platform::Event{ platform::KeyChanged{ 1, key, true, false } });
        ui.handleEvent(platform::Event{ platform::KeyChanged{ 1, key, false, false } });
        DispatchControlEvents(ui, screen, layout, model);
    }

    void FocusControlWidget(ui::Ui& ui, ui::ScreenId screen,
        const JonesUiControlsLayout& layout, JonesUiControlsModel& model, std::size_t target,
        std::size_t numWidgets)
    {
        for ( std::size_t step = 0; step <= numWidgets; ++step )
        {
            if ( ui.focusedWidget() == target )
            {
                return;
            }
            TapControlKey(ui, screen, layout, model, platform::Key::Down);
        }
        FAIL("could not focus the requested Controls widget");
    }
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST_CASE("picking the built-in Modern scheme switches the keyboard style row")
{
    SchemeStyleTestContext testContext;
    JonesControlsConfig config;
    REQUIRE(LoadConfig(config));
    config.selectedShemeIdx = 3;
    testContext.StartControls();

    sithControl_SetModernKeyboardStyle(false);
    sithControl_SetModernGamepadStyle(false);
    REQUIRE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "classic"));
    REQUIRE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE,
        "classic"));

    JonesUiControlsModel model;
    REQUIRE(JonesUiControls_InitModel(model, config));
    REQUIRE(model.selected == 3u);
    REQUIRE_FALSE(model.bKeyboardModern);
    REQUIRE_FALSE(model.bGamepadModern);

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);
    JonesUiControlsLayout layout;
    const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
    const ui::ScreenId screenId = ui.push(screen);
    REQUIRE(screenId != ui::kInvalidScreen);

    REQUIRE(ui.focusedWidget() == layout.scheme);
    CHECK(ChoiceIndex(ui, screenId, layout.keyboardStyle) == 1u);
    CHECK(ChoiceIndex(ui, screenId, layout.gamepadStyle) == 1u);

    TapControlKey(ui, screenId, layout, model, platform::Key::Left);

    CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 0u);
    CHECK(model.selected == 4u);
    CHECK(model.bKeyboardModern);
    CHECK_FALSE(model.bGamepadModern);
    CHECK(ChoiceIndex(ui, screenId, layout.keyboardStyle) == 0u);
    CHECK(ChoiceIndex(ui, screenId, layout.gamepadStyle) == 1u);

    // Changing the row back before Apply is honored and kept.
    FocusControlWidget(ui, screenId, layout, model, layout.keyboardStyle,
        screen.widgets.size());
    TapControlKey(ui, screenId, layout, model, platform::Key::Right);
    CHECK_FALSE(model.bKeyboardModern);
    CHECK(ChoiceIndex(ui, screenId, layout.keyboardStyle) == 1u);

    REQUIRE(JonesUiControls_Apply(model, config) == 1);
    CHECK_FALSE(sithControl_IsModernKeyboardStyle());
    CHECK_FALSE(sithControl_IsModernGamepadStyle());
    char aStyle[16] = { 0 };
    REQUIRE(stdConfig_GetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        aStyle, sizeof(aStyle), ""));
    CHECK(std::string(aStyle) == "classic");
    REQUIRE(stdConfig_GetString(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE,
        aStyle, sizeof(aStyle), ""));
    CHECK(std::string(aStyle) == "classic");

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&config);
}

TEST_CASE("opening the tab on the Modern scheme or picking another scheme leaves the styles")
{
    SchemeStyleTestContext testContext;
    JonesControlsConfig config;
    REQUIRE(LoadConfig(config));
    config.selectedShemeIdx = 4;
    testContext.StartControls();

    sithControl_SetModernKeyboardStyle(false);
    sithControl_SetModernGamepadStyle(false);
    REQUIRE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "classic"));
    REQUIRE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE,
        "classic"));

    JonesUiControlsModel model;
    REQUIRE(JonesUiControls_InitModel(model, config));
    REQUIRE(model.selected == 4u);
    REQUIRE_FALSE(model.bKeyboardModern);
    REQUIRE_FALSE(model.bGamepadModern);

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);
    JonesUiControlsLayout layout;
    const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
    const ui::ScreenId screenId = ui.push(screen);
    REQUIRE(screenId != ui::kInvalidScreen);

    // Opening the tab with the Modern scheme already selected changes nothing.
    JonesUiControls_ReadValues(ui, screenId, layout, model);
    CHECK(model.selected == 4u);
    CHECK_FALSE(model.bKeyboardModern);
    CHECK_FALSE(model.bGamepadModern);
    CHECK(ChoiceIndex(ui, screenId, layout.keyboardStyle) == 1u);
    CHECK(ChoiceIndex(ui, screenId, layout.gamepadStyle) == 1u);

    // Picking another scheme does not touch either style row.
    TapControlKey(ui, screenId, layout, model, platform::Key::Right);
    CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 1u);
    CHECK(model.selected == 3u);
    CHECK_FALSE(model.bKeyboardModern);
    CHECK_FALSE(model.bGamepadModern);
    CHECK(ChoiceIndex(ui, screenId, layout.keyboardStyle) == 1u);
    CHECK(ChoiceIndex(ui, screenId, layout.gamepadStyle) == 1u);

    REQUIRE(JonesUiControls_Apply(model, config) == 1);
    CHECK_FALSE(sithControl_IsModernKeyboardStyle());
    CHECK_FALSE(sithControl_IsModernGamepadStyle());

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&config);
}

TEST_CASE("resetting the built-in Modern scheme sets both style rows to Modern")
{
    SchemeStyleTestContext testContext;
    JonesControlsConfig config;
    REQUIRE(LoadConfig(config));
    config.selectedShemeIdx = 4;
    testContext.StartControls();

    sithControl_SetModernKeyboardStyle(false);
    sithControl_SetModernGamepadStyle(false);
    REQUIRE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "classic"));
    REQUIRE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE,
        "classic"));

    JonesUiControlsModel model;
    REQUIRE(JonesUiControls_InitModel(model, config));
    REQUIRE(model.selected == 4u);

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);
    JonesUiControlsLayout layout;
    const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
    const ui::ScreenId screenId = ui.push(screen);
    REQUIRE(screenId != ui::kInvalidScreen);

    CHECK(ChoiceIndex(ui, screenId, layout.keyboardStyle) == 1u);
    CHECK(ChoiceIndex(ui, screenId, layout.gamepadStyle) == 1u);

    testContext.platform.PushKey(platform::Key::Enter);
    REQUIRE(JonesUiControls_HandleAction(ui, screenId, 13, &painter, model, layout));

    CHECK(model.bKeyboardModern);
    CHECK(model.bGamepadModern);
    CHECK(ChoiceIndex(ui, screenId, layout.keyboardStyle) == 0u);
    CHECK(ChoiceIndex(ui, screenId, layout.gamepadStyle) == 0u);

    REQUIRE(JonesUiControls_Apply(model, config) == 1);
    CHECK(sithControl_IsModernKeyboardStyle());
    CHECK(sithControl_IsModernGamepadStyle());
    char aStyle[16] = { 0 };
    REQUIRE(stdConfig_GetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        aStyle, sizeof(aStyle), ""));
    CHECK(std::string(aStyle) == "modern");
    REQUIRE(stdConfig_GetString(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE,
        aStyle, sizeof(aStyle), ""));
    CHECK(std::string(aStyle) == "modern");

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&config);
}

TEST_CASE("resetting another scheme leaves the style rows alone")
{
    SchemeStyleTestContext testContext;
    JonesControlsConfig config;
    REQUIRE(LoadConfig(config));
    config.selectedShemeIdx = 3;
    testContext.StartControls();

    sithControl_SetModernKeyboardStyle(false);
    sithControl_SetModernGamepadStyle(false);
    REQUIRE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "classic"));
    REQUIRE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE,
        "classic"));

    JonesUiControlsModel model;
    REQUIRE(JonesUiControls_InitModel(model, config));
    REQUIRE(model.selected == 3u);

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);
    JonesUiControlsLayout layout;
    const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
    const ui::ScreenId screenId = ui.push(screen);
    REQUIRE(screenId != ui::kInvalidScreen);

    testContext.platform.PushKey(platform::Key::Enter);
    REQUIRE(JonesUiControls_HandleAction(ui, screenId, 13, &painter, model, layout));

    CHECK_FALSE(model.bKeyboardModern);
    CHECK_FALSE(model.bGamepadModern);
    CHECK(ChoiceIndex(ui, screenId, layout.keyboardStyle) == 1u);
    CHECK(ChoiceIndex(ui, screenId, layout.gamepadStyle) == 1u);

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&config);
}

TEST_CASE("the Options screen stores the Modern scheme's keyboard style on Apply")
{
    SchemeStyleTestContext testContext;
    JonesControlsConfig config;
    REQUIRE(LoadConfig(config));
    config.selectedShemeIdx = 3;
    testContext.StartControls();

    sithControl_SetModernKeyboardStyle(false);
    sithControl_SetModernGamepadStyle(false);
    REQUIRE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "classic"));
    REQUIRE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE,
        "classic"));

    JonesSoundSettings sound{};
    sound.maxSoundVolume = 1.0f;
    JonesUiOptionsData data;
    data.bEnhancedProfile = true;
    data.pSoundSettings   = &sound;
    data.pControlsConfig  = &config;

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);

    // Controls tab, pick the Modern scheme (Classic -> Modern), then wrap from the scheme row to
    // Apply and accept.
    testContext.platform.PushKey(platform::Key::E);
    testContext.platform.PushKey(platform::Key::Left);
    testContext.platform.PushKey(platform::Key::Up);
    testContext.platform.PushKey(platform::Key::Enter);

    REQUIRE(JonesUiOptions_RunOptionsScreen(ui, &painter, data) == 1);
    CHECK(sithControl_IsModernKeyboardStyle());
    CHECK_FALSE(sithControl_IsModernGamepadStyle());

    char aStyle[16] = { 0 };
    REQUIRE(stdConfig_GetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        aStyle, sizeof(aStyle), ""));
    CHECK(std::string(aStyle) == "modern");
    REQUIRE(stdConfig_GetString(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE,
        aStyle, sizeof(aStyle), ""));
    CHECK(std::string(aStyle) == "classic");

    char aConfigured[128] = { 0 };
    REQUIRE(stdConfig_GetString(JONESCONFIG_CFG_CONTROLS_CONFIGFILE, aConfigured,
        sizeof(aConfigured), ""));
    CHECK(std::string(aConfigured) == "Modern keyboard and gamepad");

    jonesConfig_FreeControlConfigEntry(&config);
}
#else
TEST_CASE("non-QOL builds keep the style rows Classic when the scheme changes")
{
    SchemeStyleTestContext testContext;
    JonesControlsConfig config;
    REQUIRE(LoadConfig(config));
    config.selectedShemeIdx = 3;
    testContext.StartControls();
    REQUIRE_FALSE(stdConfig_Contains(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE));
    REQUIRE_FALSE(stdConfig_Contains(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE));

    JonesUiControlsModel model;
    REQUIRE(JonesUiControls_InitModel(model, config));
    REQUIRE(model.selected == 3u);

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);
    JonesUiControlsLayout layout;
    const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
    const ui::ScreenId screenId = ui.push(screen);
    REQUIRE(screenId != ui::kInvalidScreen);

    TapControlKey(ui, screenId, layout, model, platform::Key::Left);
    CHECK(model.selected == 4u);
    CHECK_FALSE(model.bKeyboardModern);
    CHECK_FALSE(model.bGamepadModern);
    CHECK(ChoiceIndex(ui, screenId, layout.keyboardStyle) == 1u);
    CHECK(ChoiceIndex(ui, screenId, layout.gamepadStyle) == 1u);

    REQUIRE(JonesUiControls_Apply(model, config) == 1);
    CHECK_FALSE(sithControl_IsModernKeyboardStyle());
    CHECK_FALSE(sithControl_IsModernGamepadStyle());
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE));
    CHECK_FALSE(stdConfig_Contains(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE));

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&config);
}
#endif
