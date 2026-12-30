// Added: the tests of the game's menu navigation map: hover focus in both profiles, W/S/A/D only
// in the Modern keyboard style, and Options updating the map while it is still open.
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <babylon/cvars/Registry.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/Keys.h>
#include <babylon/platform/Platform.h>
#include <babylon/platform/Window.h>
#include <babylon/time/NullClock.h>
#include <babylon/ui/NullPainter.h>
#include <babylon/ui/Screen.h>
#include <babylon/ui/Ui.h>

#include <Jones3D/Platform/Babylon/JonesUiBrightnessCalibration.h>
#include <Jones3D/Platform/Babylon/JonesUiControls.h>
#include <Jones3D/Platform/Babylon/JonesUiDisplaySettings.h>
#include <Jones3D/Platform/Babylon/JonesUiEndScreens.h>
#include <Jones3D/Platform/Babylon/JonesUiGameplaySettings.h>
#include <Jones3D/Platform/Babylon/JonesUiMainMenu.h>
#include <Jones3D/Platform/Babylon/JonesUiNavigation.h>
#include <Jones3D/Platform/Babylon/JonesUiOptions.h>
#include <Jones3D/Platform/Babylon/JonesUiPauseMenu.h>
#include <Jones3D/Platform/Babylon/JonesUiSaveLoad.h>
#include <Jones3D/Platform/Babylon/JonesUiSoundSettings.h>
#include <Jones3D/Platform/Babylon/JonesUiStore.h>

#include <sith/Devices/sithControl.h>
#include <sith/types.h>

#include <std/Babylon/stdBabylon.h>
#include <std/General/std.h>
#include <std/General/stdConfig.h>

#include "JonesUiSettingsTestSupport.h"

void JonesUiModalMessage_AppendScreensForTest(std::vector<babylon::ui::Screen>& screens);

namespace
{
    using namespace babylon;
    using namespace babylon::ui;

    struct StyleGuard
    {
        bool bKeyboardModern = sithControl_IsModernKeyboardStyle();

        ~StyleGuard()
        {
            sithControl_SetModernKeyboardStyle(bKeyboardModern);
        }
    };

    void CheckWasd(const NavigationMap& map, bool bExpected)
    {
        if ( bExpected )
        {
            CHECK(map.altUp == platform::Key::W);
            CHECK(map.altDown == platform::Key::S);
            CHECK(map.altLeft == platform::Key::A);
            CHECK(map.altRight == platform::Key::D);
        }
        else
        {
            CHECK(map.altUp == platform::Key::Unknown);
            CHECK(map.altDown == platform::Key::Unknown);
            CHECK(map.altLeft == platform::Key::Unknown);
            CHECK(map.altRight == platform::Key::Unknown);
        }
    }

    class SnapshotPlatform final : public platform::Platform
    {
    public:
        struct Queued
        {
            platform::Event event;
            bool bSnapshot = false;
        };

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
                if ( ++m_emptyPolls > 200 )
                {
                    m_emptyPolls = 0;
                    return platform::Event{ platform::QuitRequested{} };
                }

                return std::nullopt;
            }

            m_emptyPolls = 0;
            m_delivering = true;
            const Queued queued = m_events.front();
            m_events.pop_front();
            if ( queued.bSnapshot && m_pUi && m_pSnapshot )
            {
                *m_pSnapshot = m_pUi->navigationMap();
                ++m_numSnapshots;
            }
            return queued.event;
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

        void SetSnapshotTarget(const Ui* pUi, NavigationMap* pSnapshot)
        {
            m_pUi       = pUi;
            m_pSnapshot = pSnapshot;
        }

        bool SnapshotTaken() const
        {
            return m_numSnapshots >= 2;
        }

        void PushKey(platform::Key key)
        {
            m_events.push_back(Queued{ platform::Event{
                platform::KeyChanged{ 1, key, true, false } } });
            m_events.push_back(Queued{ platform::Event{
                platform::KeyChanged{ 1, key, false, false } } });
        }

        void PushSnapshot()
        {
            m_events.push_back(Queued{ platform::Event{
                platform::WindowFocusChanged{ 1, true } }, true });
        }

    private:
        std::deque<Queued> m_events;
        bool m_delivering       = false;
        int m_numSnapshots      = 0;
        int m_emptyPolls        = 0;
        const Ui* m_pUi         = nullptr;
        NavigationMap* m_pSnapshot = nullptr;
    };
}

TEST_CASE("the menu navigation map has hover focus in both styles and WASD only in Modern")
{
    const NavigationMap modern = JonesUiNavigation_CreateMap(true);
    CHECK(modern.hoverFocuses);
    CheckWasd(modern, true);
    CHECK(modern.up == platform::Key::Up);
    CHECK(modern.down == platform::Key::Down);
    CHECK(modern.left == platform::Key::Left);
    CHECK(modern.right == platform::Key::Right);
    CHECK(modern.accept == platform::Key::Enter);
    CHECK(modern.back == platform::Key::Escape);

    const NavigationMap classic = JonesUiNavigation_CreateMap(false);
    CHECK(classic.hoverFocuses);
    CheckWasd(classic, false);
    CHECK(classic.up == platform::Key::Up);
    CHECK(classic.down == platform::Key::Down);
    CHECK(classic.left == platform::Key::Left);
    CHECK(classic.right == platform::Key::Right);
}

TEST_CASE("applying the menu map follows Modern, Classic and a style change")
{
    StyleGuard guard;
    ui::NullPainter painter;
    cvars::Registry registry;
    Ui ui(painter, registry);

#ifdef J3D_QOL_IMPROVEMENTS
    constexpr bool kQolBuild = true;
#else
    constexpr bool kQolBuild = false;
#endif

    sithControl_SetModernKeyboardStyle(true);
    REQUIRE(JonesUiNavigation_Apply(ui));
    CHECK(ui.navigationMap().hoverFocuses);
    CheckWasd(ui.navigationMap(), kQolBuild);

    sithControl_SetModernKeyboardStyle(false);
    REQUIRE(JonesUiNavigation_Apply(ui));
    CHECK(ui.navigationMap().hoverFocuses);
    CheckWasd(ui.navigationMap(), false);

    sithControl_SetModernKeyboardStyle(true);
    REQUIRE(JonesUiNavigation_Apply(ui));
    CHECK(ui.navigationMap().hoverFocuses);
    CheckWasd(ui.navigationMap(), kQolBuild);
}

TEST_CASE("every appended test screen still builds on the game's navigation map")
{
    std::vector<Screen> screens;
    JonesUiMainMenu_AppendScreensForTest(screens);
    JonesUiModalMessage_AppendScreensForTest(screens);
    JonesUiSaveLoad_AppendScreensForTest(screens);
    JonesUiStore_AppendScreensForTest(screens);
    JonesUiControls_AppendScreensForTest(screens);
    JonesUiDisplay_AppendScreensForTest(screens);
    JonesUiBrightness_AppendScreensForTest(screens);
    JonesUiGameplay_AppendScreensForTest(screens);
    JonesUiSound_AppendScreensForTest(screens);

    screens.push_back(JonesUiPauseMenu_BuildScreen());

    const JonesUiOptionsData optionsData{};
    for ( std::size_t tab = 0; tab < 5; ++tab )
    {
        screens.push_back(JonesUiOptions_BuildTabScreenForTest(tab, optionsData));
    }

    const SithGameStatistics statistics{};
    screens.push_back(JonesUiStatistics_BuildScreen(statistics, 0));
    screens.push_back(JonesUiLevelCompleted_BuildScreen(0, 0, 0, 0, 0));
    screens.push_back(JonesUiGameOver_BuildScreen(true));

    ui::NullPainter painter;
    cvars::Registry registry;
    std::size_t numBuilt = 0;
    for ( const Screen& screen : screens )
    {
        Ui ui(painter, registry);
        REQUIRE(ui.setViewport(480, 480));
        REQUIRE(ui.setNavigation(JonesUiNavigation_CreateMap(true)));
        CHECK(ui.push(screen) != kInvalidScreen);
        ++numBuilt;
    }

    CHECK(numBuilt >= 17u);
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST_CASE("Options updates the menu map at once when the keyboard style changes")
{
    using namespace JonesUiSettingsTest;

    SettingsTestContext testContext;
    ConfigTest config;
    StyleGuard styleGuard;

    StdDisplayEnvironment env;
    StdDisplayInfo info;
    std::vector<StdVideoMode> aModes;
    BuildDisplayEnv(env, info, aModes);

    JonesDisplaySettings display = DefaultDisplaySettings();
    JonesSoundSettings sound{};
    sound.maxSoundVolume = 1.0f;
    JonesControlsConfig controls{};

    sithControl_SetModernKeyboardStyle(true);

    JonesUiOptionsData data;
    data.bEnhancedProfile = true;
    data.pDisplayEnv      = &env;
    data.pDisplaySettings = &display;
    data.pSoundSettings   = &sound;
    data.pControlsConfig  = &controls;

    SnapshotPlatform platform;
    testContext.context.pPlatform = &platform;

    ui::NullPainter painter;
    ui::Ui ui(painter, testContext.cvars);
    REQUIRE(ui.setViewport(480, 480));
    REQUIRE(JonesUiNavigation_ApplyStyle(ui, true));
    CHECK(ui.navigationMap().altUp == platform::Key::W);

    NavigationMap classicSnapshot;
    NavigationMap modernSnapshot;
    platform.PushKey(platform::Key::E);     // Controls tab
    platform.PushKey(platform::Key::Down);  // New
    platform.PushKey(platform::Key::Down);  // Mouse camera
    platform.PushKey(platform::Key::Down);  // Keyboard & mouse style
    platform.PushKey(platform::Key::Right); // Modern -> Classic
    platform.SetSnapshotTarget(&ui, &classicSnapshot);
    platform.PushSnapshot();
    platform.PushKey(platform::Key::Left); // Classic -> Modern
    platform.SetSnapshotTarget(&ui, &modernSnapshot);
    platform.PushSnapshot();
    platform.PushKey(platform::Key::Escape);

    REQUIRE(JonesUiOptions_RunOptionsScreen(ui, &painter, data) == 1);
    CHECK(platform.SnapshotTaken());
    CheckWasd(classicSnapshot, false);
    CheckWasd(modernSnapshot, true);
    CheckWasd(ui.navigationMap(), true);
    CHECK(sithControl_IsModernKeyboardStyle());
}
#endif
