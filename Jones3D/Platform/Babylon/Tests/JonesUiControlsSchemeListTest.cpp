// Added: tests of the Controls scheme picker's visible rows and labels (ADR-0029, 2026-12-27).
#include <doctest.h>

#include <algorithm>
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
#include <babylon/ui/Widget.h>

#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesUiControls.h>
#include <Jones3D/Platform/Babylon/JonesUiControlsSchemeList.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/types.h>

#include <sith/Devices/sithControl.h>
#include <sith/Main/sithMain.h>

#include <std/Babylon/stdBabylon.h>
#include <std/General/std.h>
#include <std/General/stdConfig.h>

namespace
{
    using namespace babylon;
    using namespace JonesUiControlsInternal;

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

        void PushText(const std::string& text)
        {
            m_events.push_back(platform::Event{ platform::TextInput{ 1, text } });
        }

    private:
        std::deque<platform::Event> m_events;
        bool m_delivering = false;
        int m_emptyPolls  = 0;
    };

    // One temp key-sets directory, config file and Babylon context for a case.
    class SchemeListTestContext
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

        SchemeListTestContext()
        {
            std::error_code error;
            tempDir = std::filesystem::temp_directory_path(error);
            REQUIRE_FALSE(error);
            tempDir /= "jones3d-ui-scheme-list-" + std::to_string((unsigned)std::rand());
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

        ~SchemeListTestContext()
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

        SchemeListTestContext(const SchemeListTestContext&) = delete;
        SchemeListTestContext& operator=(const SchemeListTestContext&) = delete;

        void StartControls()
        {
            REQUIRE(sithControl_Startup(0) == 0);
            REQUIRE(sithControl_Open() == 1);
        }
    };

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

    JonesControlsScheme MakeNamedScheme(const char* pName)
    {
        JonesControlsScheme scheme;
        std::memset(&scheme, 0, sizeof(scheme));
        std::snprintf(scheme.aName, sizeof(scheme.aName), "%s", pName);
        return scheme;
    }
}

TEST_CASE("fresh config shows Modern then Classic and the opened Classic row is selected")
{
    LanguageGuard language;
    SchemeListTestContext testContext;
    JonesControlsConfig config;
    REQUIRE(LoadConfig(config));
    REQUIRE(JonesControlSchemes_GetNumDefaultSchemes() == 5u);
    config.selectedShemeIdx = 3;
    testContext.StartControls();

    JonesUiControlsModel model;
    REQUIRE(JonesUiControls_InitModel(model, config));
    CHECK(model.selected == 3u);
    CHECK(model.openedScheme == 3u);

    const std::vector<std::size_t> expected = { 4u, 3u };
    CHECK(VisibleSchemes(model) == expected);
    CHECK(SchemeIndexAtRow(model, 0) == 4u);
    CHECK(SchemeIndexAtRow(model, 1) == 3u);
    CHECK(SchemeIndexAtRow(model, 2) == kNoScheme);
    CHECK(RowForSchemeIndex(model, 4) == 0u);
    CHECK(RowForSchemeIndex(model, 3) == 1u);
    CHECK(RowForSchemeIndex(model, 0) == kNoScheme);

    CHECK(SchemeLabel(config, 4) == "Modern keyboard and gamepad");
    CHECK(SchemeLabel(config, 3) == "Classic keyboard and gamepad");
    CHECK(SchemeLabel(config, 0) == config.aSchemes[0].aName);
    CHECK(SchemeLabel(config, config.numSchemes).empty());

    JonesUiText_SetLanguage(JonesUiLanguage::German);
    CHECK(SchemeLabel(config, 4) == "Tastatur und Gamepad (modern)");
    CHECK(SchemeLabel(config, 3) == "Tastatur und Gamepad (klassisch)");
    JonesUiText_SetLanguage(JonesUiLanguage::English);

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);
    JonesUiControlsLayout layout;
    const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
    const ui::Choice* pChoice = std::get_if<ui::Choice>(&screen.widgets[layout.scheme]);
    REQUIRE(pChoice != nullptr);
    REQUIRE(pChoice->options.size() == 2u);
    CHECK(pChoice->options[0] == "Modern keyboard and gamepad");
    CHECK(pChoice->options[1] == "Classic keyboard and gamepad");
    CHECK(pChoice->selected == 1u);

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&config);
}

TEST_CASE("the scheme label overload names Classic and keeps a custom stored name")
{
    LanguageGuard language;

    CHECK(SchemeLabel(kModernScheme, "Modern keyboard and gamepad")
        == "Modern keyboard and gamepad");
    CHECK(SchemeLabel(kClassicScheme, "Keyboard and gamepad")
        == "Classic keyboard and gamepad");
    CHECK(SchemeLabel(5, "Custom scheme") == "Custom scheme");
    CHECK(SchemeLabel(0, "JONES_STR_DFLTKEY") == "JONES_STR_DFLTKEY");
    CHECK(SchemeLabel(5, nullptr).empty());

    JonesUiText_SetLanguage(JonesUiLanguage::German);
    CHECK(SchemeLabel(kModernScheme, "Modern keyboard and gamepad")
        == "Tastatur und Gamepad (modern)");
    CHECK(SchemeLabel(kClassicScheme, "Keyboard and gamepad")
        == "Tastatur und Gamepad (klassisch)");
}

TEST_CASE("an opened original preset stays as the third row while flipping the picker")
{
    LanguageGuard language;
    SchemeListTestContext testContext;
    testContext.StartControls();

    for ( std::size_t preset = 0; preset < 3; ++preset )
    {
        INFO("preset " << preset);
        JonesControlsConfig config;
        REQUIRE(LoadConfig(config));
        config.selectedShemeIdx = (int)preset;

        JonesUiControlsModel model;
        REQUIRE(JonesUiControls_InitModel(model, config));
        REQUIRE(model.selected == preset);
        REQUIRE(model.openedScheme == preset);

        const std::vector<std::size_t> expected = { 4u, 3u, preset };
        CHECK(VisibleSchemes(model) == expected);
        CHECK(SchemeIndexAtRow(model, 2) == preset);
        CHECK(RowForSchemeIndex(model, preset) == 2u);
        CHECK(SchemeLabel(model.working, preset) == model.working.aSchemes[preset].aName);

        ui::NullPainter painter;
        ui::Ui ui(painter, testContext.cvars);
        JonesUiControlsLayout layout;
        const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
        const ui::ScreenId screenId = ui.push(screen);
        REQUIRE(screenId != ui::kInvalidScreen);
        REQUIRE(ui.focusedWidget() == layout.scheme);
        REQUIRE(ChoiceIndex(ui, screenId, layout.scheme) == 2u);

        // Row 2 (the preset) -> Classic -> Modern, then back to Classic.
        TapControlKey(ui, screenId, layout, model, platform::Key::Left);
        CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 1u);
        CHECK(model.selected == 3u);
        TapControlKey(ui, screenId, layout, model, platform::Key::Left);
        CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 0u);
        CHECK(model.selected == 4u);
        TapControlKey(ui, screenId, layout, model, platform::Key::Right);
        CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 1u);
        CHECK(model.selected == 3u);

        // The preset row stays after picking other schemes.
        CHECK(VisibleSchemes(model) == expected);
        CHECK(SchemeIndexAtRow(model, 2) == preset);

        JonesUiControls_FreeModel(model);
        jonesConfig_FreeControlConfigEntry(&config);
    }
}

TEST_CASE("custom schemes follow the two built-ins and New and Delete keep row and index in step")
{
    LanguageGuard language;
    SchemeListTestContext testContext;
    testContext.StartControls();

    JonesControlsConfig config;
    REQUIRE(LoadConfig(config));

    std::size_t inserted = 0;
    const JonesControlsScheme beta = MakeNamedScheme("Beta");
    REQUIRE(JonesUiControls_InsertScheme(config, beta, inserted));
    CHECK(inserted == 5u);
    const JonesControlsScheme alpha = MakeNamedScheme("Alpha");
    REQUIRE(JonesUiControls_InsertScheme(config, alpha, inserted));
    CHECK(inserted == 5u);
    REQUIRE(config.numSchemes == 7u);
    config.selectedShemeIdx = 4;

    JonesUiControlsModel model;
    REQUIRE(JonesUiControls_InitModel(model, config));
    CHECK(model.selected == 4u);

    const std::vector<std::size_t> expected = { 4u, 3u, 5u, 6u };
    CHECK(VisibleSchemes(model) == expected);
    CHECK(SchemeIndexAtRow(model, 2) == 5u);
    CHECK(SchemeIndexAtRow(model, 3) == 6u);
    CHECK(RowForSchemeIndex(model, 5) == 2u);
    CHECK(RowForSchemeIndex(model, 6) == 3u);
    CHECK(SchemeLabel(model.working, 5) == "Alpha");
    CHECK(SchemeLabel(model.working, 6) == "Beta");

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);
    JonesUiControlsLayout layout;
    const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
    const ui::ScreenId screenId = ui.push(screen);
    REQUIRE(screenId != ui::kInvalidScreen);
    REQUIRE(ui.focusedWidget() == layout.scheme);
    REQUIRE(ChoiceIndex(ui, screenId, layout.scheme) == 0u);

    TapControlKey(ui, screenId, layout, model, platform::Key::Right);
    CHECK(model.selected == 3u);
    TapControlKey(ui, screenId, layout, model, platform::Key::Right);
    CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 2u);
    CHECK(model.selected == 5u);
    TapControlKey(ui, screenId, layout, model, platform::Key::Right);
    CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 3u);
    CHECK(model.selected == 6u);

    // New creates Gamma after Beta and selects its row.
    testContext.platform.PushText("Gamma");
    testContext.platform.PushKey(platform::Key::Enter);
    testContext.platform.PushKey(platform::Key::Tab);
    testContext.platform.PushKey(platform::Key::Enter);
    REQUIRE(JonesUiControls_HandleAction(ui, screenId, 10, &painter, model, layout));
    REQUIRE(model.working.numSchemes == 8u);
    CHECK(model.selected == 7u);
    CHECK(model.openedScheme == 4u);
    CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 4u);
    CHECK(SchemeIndexAtRow(model, 4) == 7u);
    CHECK(RowForSchemeIndex(model, model.selected) == 4u);

    // Delete removes Gamma and selects the visible scheme on its row.
    REQUIRE(JonesUiControls_HandleAction(ui, screenId, 11, &painter, model, layout));
    REQUIRE(model.working.numSchemes == 7u);
    CHECK(model.selected == 6u);
    CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 3u);
    CHECK(SchemeIndexAtRow(model, 3) == 6u);
    CHECK(RowForSchemeIndex(model, model.selected) == 3u);

    JonesUiControls_FreeModel(model);
    jonesConfig_FreeControlConfigEntry(&config);
}

TEST_CASE("picking Classic or Modern applies the stored scheme names")
{
    LanguageGuard language;
    SchemeListTestContext testContext;
    JonesControlsConfig config;
    REQUIRE(LoadConfig(config));
    config.selectedShemeIdx = 4;
    testContext.StartControls();

    JonesUiControlsModel model;
    REQUIRE(JonesUiControls_InitModel(model, config));
    REQUIRE(model.selected == 4u);

    {
        ui::NullPainter painter;
        ui::Ui ui(painter, testContext.cvars);
        JonesUiControlsLayout layout;
        const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
        const ui::ScreenId screenId = ui.push(screen);
        REQUIRE(screenId != ui::kInvalidScreen);
        REQUIRE(ui.focusedWidget() == layout.scheme);
        REQUIRE(ChoiceIndex(ui, screenId, layout.scheme) == 0u);

        TapControlKey(ui, screenId, layout, model, platform::Key::Right);
        CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 1u);
        CHECK(model.selected == 3u);

        REQUIRE(JonesUiControls_Apply(model, config) == 1);
        char aConfigured[128] = { 0 };
        REQUIRE(stdConfig_GetString(JONESCONFIG_CFG_CONTROLS_CONFIGFILE, aConfigured,
            sizeof(aConfigured), ""));
        CHECK(std::string(aConfigured) == "Keyboard and gamepad");
        ui.pop();
    }
    JonesUiControls_FreeModel(model);

    // A fresh model now opens on the applied Classic scheme; pick Modern and apply.
    JonesUiControlsModel modernModel;
    REQUIRE(JonesUiControls_InitModel(modernModel, config));
    REQUIRE(modernModel.selected == 3u);

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);
    JonesUiControlsLayout layout;
    const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(modernModel, layout);
    const ui::ScreenId screenId = ui.push(screen);
    REQUIRE(screenId != ui::kInvalidScreen);
    REQUIRE(ui.focusedWidget() == layout.scheme);
    REQUIRE(ChoiceIndex(ui, screenId, layout.scheme) == 1u);

    TapControlKey(ui, screenId, layout, modernModel, platform::Key::Left);
    CHECK(ChoiceIndex(ui, screenId, layout.scheme) == 0u);
    CHECK(modernModel.selected == 4u);

    REQUIRE(JonesUiControls_Apply(modernModel, config) == 1);
    char aConfigured[128] = { 0 };
    REQUIRE(stdConfig_GetString(JONESCONFIG_CFG_CONTROLS_CONFIGFILE, aConfigured,
        sizeof(aConfigured), ""));
    CHECK(std::string(aConfigured) == "Modern keyboard and gamepad");

    JonesUiControls_FreeModel(modernModel);
    jonesConfig_FreeControlConfigEntry(&config);
}

TEST_CASE("a configured name not in the list selects the style default and shows no preset")
{
    LanguageGuard language;
    SchemeListTestContext testContext;
    testContext.StartControls();
    REQUIRE(stdConfig_SetString(JONESCONFIG_CFG_CONTROLS_CONFIGFILE, "Missing Scheme"));

    const bool aStyles[] = { false, true };
    for ( bool bModern : aStyles )
    {
        INFO("modern style " << bModern);
        sithControl_SetModernControlStyle(bModern);
        const std::size_t expected = JonesUiControls_DefaultSchemeIndex();

        JonesControlsConfig config;
        REQUIRE(LoadConfig(config));
        REQUIRE(config.selectedShemeIdx == -1);

        JonesUiControlsModel model;
        REQUIRE(JonesUiControls_InitModel(model, config));
        CHECK(model.selected == expected);
        CHECK(model.openedScheme == expected);

        const std::vector<std::size_t> schemes = VisibleSchemes(model);
        CHECK(schemes == std::vector<std::size_t>{ 4u, 3u });
        for ( std::size_t preset = 0; preset < 3; ++preset )
        {
            CHECK(std::find(schemes.begin(), schemes.end(), preset) == schemes.end());
        }

        ui::NullPainter painter;
        ui::Ui ui(painter, testContext.cvars);
        JonesUiControlsLayout layout;
        const ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
        const ui::Choice* pChoice = std::get_if<ui::Choice>(&screen.widgets[layout.scheme]);
        REQUIRE(pChoice != nullptr);
        REQUIRE(pChoice->options.size() == 2u);
        CHECK(pChoice->options[0] == "Modern keyboard and gamepad");
        CHECK(pChoice->options[1] == "Classic keyboard and gamepad");
        CHECK(pChoice->selected == RowForSchemeIndex(model, expected));

        JonesUiControls_FreeModel(model);
        jonesConfig_FreeControlConfigEntry(&config);
    }
}
