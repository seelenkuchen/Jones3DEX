// Added: the mouse and WASD tests of the Babylon column's Store screen (ADR-0026). They drive
// the real runner with scripted pointer/key events and a NullClock, so clicks on the plus and
// minus signs, the whole-number display, the balance limit and a message box stopping a held
// button are checked without a window or a GPU.
#include <doctest.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <babylon/cvars/Registry.h>
#include <babylon/files/FileSystem.h>
#include <babylon/files/SdlFileSystem.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/Keys.h>
#include <babylon/platform/Platform.h>
#include <babylon/platform/Window.h>
#include <babylon/time/NullClock.h>
#include <babylon/ui/NullPainter.h>
#include <babylon/ui/Screen.h>
#include <babylon/ui/Skin.h>
#include <babylon/ui/Types.h>
#include <babylon/ui/Ui.h>

#include <Jones3D/Display/JonesHudConstants.h>
#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Platform/Babylon/JonesUiNavigation.h>
#include <Jones3D/Platform/Babylon/JonesUiStore.h>

#include <sith/Devices/sithControl.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/std.h>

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

        std_g_pHS = &g_hostServices;
    }

    // Delivers one event per modal frame. The pump drains a platform until pollEvent returns
    // empty, so each event is followed by one empty answer to end that frame. If a screen never
    // closes, a quit request ends it with its back result instead of hanging the suite.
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
                if ( ++m_emptyPolls > 200 )
                {
                    m_emptyPolls = 0;
                    return platform::Event{ platform::QuitRequested{} };
                }

                return std::nullopt;
            }

            m_emptyPolls = 0;
            m_delivering = true;
            Queued queued = m_events.front();
            m_events.pop_front();
            if ( queued.advanceMsec && m_pClock )
            {
                static_cast<void>(m_pClock->advance(
                    std::chrono::milliseconds(queued.advanceMsec)));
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

        void PushKey(platform::Key key)
        {
            m_events.push_back(Queued{ platform::Event{
                platform::KeyChanged{ 1, key, true, false } } });
            m_events.push_back(Queued{ platform::Event{
                platform::KeyChanged{ 1, key, false, false } } });
        }

        void PushMouseMove(float x, float y)
        {
            m_events.push_back(Queued{ platform::Event{ platform::MouseMoved{ 1, x, y } } });
        }

        void PushMouseButton(platform::MouseButton button, bool down)
        {
            m_events.push_back(Queued{ platform::Event{
                platform::MouseButtonChanged{ 1, button, down } } });
        }

        void PushMarker(std::uint32_t advanceMsec)
        {
            m_events.push_back(Queued{ platform::Event{
                platform::WindowFocusChanged{ 1, true } }, advanceMsec });
        }

        void PushQuit()
        {
            m_events.push_back(Queued{ platform::Event{ platform::QuitRequested{} } });
        }

        void SetClock(time::NullClock* pClock)
        {
            m_pClock = pClock;
        }

    private:
        struct Queued
        {
            platform::Event event;
            std::uint32_t advanceMsec = 0;
        };

        std::deque<Queued> m_events;
        time::NullClock* m_pClock = nullptr;
        bool m_delivering = false;
        int m_emptyPolls  = 0;
    };

    struct ScreenTestContext
    {
        ScriptedPlatform platform;
        time::NullClock clock;
        time::NullClock virtualClock;
        std::unique_ptr<files::FileSystem> pFileSystem;
        cvars::Registry cvars;
        StdBabylonContext context{};

        ScreenTestContext()
        {
            pFileSystem = files::createSdlFileSystem();

            context.pClock          = &clock;
            context.pVirtualClock   = &virtualClock;
            context.pFileSystem     = pFileSystem.get();
            context.pPlatform       = &platform;
            context.pScriptPlatform = nullptr;
            context.pWindow         = nullptr;
            context.pCvars          = &cvars;
            context.pRenderDevice   = nullptr;

            stdBabylon_SetContext(&context);
            if ( stdBabylonEvents_PeekQuitRequest() )
            {
                static_cast<void>(stdBabylonEvents_TakeQuitRequest());
            }

            platform.SetClock(&clock);
            SetupHostServices();
        }

        ~ScreenTestContext()
        {
            stdBabylon_SetContext(nullptr);
        }
    };

    int MakeItemState(bool bAvailable, int held, int menuID)
    {
        return (int)(((std::uint32_t)menuID << 16) | ((std::uint32_t)held << 4)
            | (bAvailable ? 1u : 0u));
    }

    int MenuIDOf(std::size_t item)
    {
        return JonesHud_aStoreItems[item].menuID;
    }

    struct StoreRects
    {
        std::vector<babylon::ui::Rect> plus;
        std::vector<babylon::ui::Rect> minus;
        std::vector<std::string> texts;
    };

    ui::Skin StoreTestSkin(void)
    {
        ui::Skin skin;
        skin.titleHeight   = 20.0f;
        skin.rowHeight     = 20.0f;
        skin.rowSpacing    = 0.0f;
        skin.panelPadding  = 0.0f;
        skin.minPanelWidth = 100.0f;
        skin.canvasMargin  = 10.0f;
        skin.borderWidth   = 0.0f;
        skin.topMargin     = 10.0f;
        skin.placement     = ui::PanelPlacement::Top;
        skin.panel         = ui::Color{ 0.0f, 0.0f, 0.0f, 0.0f };
        skin.highlight     = ui::Color{ 0.0f, 0.0f, 0.0f, 0.0f };
        skin.highlightUnfocused = ui::Color{ 0.0f, 0.0f, 0.0f, 0.0f };
        return skin;
    }

    StoreRects DrawStoreScreen(int balance, const int* apItemsState)
    {
        StoreRects rects;
        ui::NullPainter painter(ui::NullPainterDesc{ 8.0f, 16.0f, true });
        cvars::Registry cvars;
        ui::Ui ui(painter, cvars);
        REQUIRE(ui.setViewport(480, 480));
        REQUIRE(ui.setSkin(StoreTestSkin()));

        std::vector<ui::Screen> screens;
        JonesUiStore_AppendRunScreenForTest(balance, apItemsState, screens);
        REQUIRE(screens.size() == 1u);
        REQUIRE(ui.push(screens[0]) != ui::kInvalidScreen);

        painter.clearRecorded();
        ui.draw();
        for ( const ui::RecordedCall& call : painter.recorded() )
        {
            if ( const ui::RecordedDrawText* pText = std::get_if<ui::RecordedDrawText>(&call) )
            {
                if ( pText->text == "+" )
                {
                    rects.plus.push_back(pText->rect);
                }
                else if ( pText->text == "\xE2\x88\x92" )
                {
                    rects.minus.push_back(pText->rect);
                }

                rects.texts.push_back(pText->text);
            }
        }
        return rects;
    }

    bool HasStoreText(const StoreRects& rects, const std::string& text)
    {
        for ( const std::string& drawn : rects.texts )
        {
            if ( drawn == text )
            {
                return true;
            }
        }
        return false;
    }

    void PushMouseClick(ScriptedPlatform& platform, const ui::Rect& rect)
    {
        platform.PushMouseMove(rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f);
        platform.PushMouseButton(platform::MouseButton::Left, true);
        platform.PushMouseButton(platform::MouseButton::Left, false);
    }

    struct StoreStyleGuard
    {
        bool bKeyboardModern = sithControl_IsModernKeyboardStyle();

        ~StoreStyleGuard()
        {
            sithControl_SetModernKeyboardStyle(bKeyboardModern);
        }
    };
}

TEST_CASE("the store shows whole numbers and its plus and minus buttons buy and refund")
{
    ScreenTestContext testContext;

    int aState[kJonesStoreItemCount] = {};
    aState[0] = MakeItemState(true, 3, MenuIDOf(0));
    int balance = 100;

    StoreRects rects = DrawStoreScreen(balance, aState);
    REQUIRE(rects.plus.size() == kJonesStoreItemCount);
    REQUIRE(rects.minus.size() == kJonesStoreItemCount);
    CHECK(HasStoreText(rects, "0"));
    CHECK_FALSE(HasStoreText(rects, "0.00"));

    ui::NullPainter painter(ui::NullPainterDesc{ 8.0f, 16.0f, true });
    ui::Ui ui(painter, testContext.cvars);
    REQUIRE(ui.setViewport(480, 480));
    REQUIRE(ui.setSkin(StoreTestSkin()));
    REQUIRE(JonesUiNavigation_ApplyStyle(ui, true));

    // Two purchases fill the balance; the third click at the limit does nothing, then minus
    // refunds one.
    PushMouseClick(testContext.platform, rects.plus[0]);
    PushMouseClick(testContext.platform, rects.plus[0]);
    PushMouseClick(testContext.platform, rects.plus[0]);
    PushMouseClick(testContext.platform, rects.minus[0]);
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter);
    testContext.platform.PushKey(platform::Key::Enter);

    CHECK(JonesUiStore_RunStoreScreen(ui, &painter, &balance, aState, 11) == 1);
    CHECK(balance == 50);
    CHECK((std::uint32_t)aState[0]
        == (((std::uint32_t)MenuIDOf(0) << 16) | 1u));
}

TEST_CASE("clicking plus on an item that costs more than the balance does nothing")
{
    ScreenTestContext testContext;

    int aState[kJonesStoreItemCount] = {};
    aState[0] = MakeItemState(true, 0, MenuIDOf(0));
    int balance = 40;
    REQUIRE(JonesUiStore_GetPrice(0) == 50);

    StoreRects rects = DrawStoreScreen(balance, aState);
    REQUIRE(rects.plus.size() == kJonesStoreItemCount);

    ui::NullPainter painter(ui::NullPainterDesc{ 8.0f, 16.0f, true });
    ui::Ui ui(painter, testContext.cvars);
    REQUIRE(ui.setViewport(480, 480));
    REQUIRE(ui.setSkin(StoreTestSkin()));
    REQUIRE(JonesUiNavigation_ApplyStyle(ui, true));

    PushMouseClick(testContext.platform, rects.plus[0]);
    testContext.platform.PushKey(platform::Key::Down);
    testContext.platform.PushKey(platform::Key::Enter);
    testContext.platform.PushKey(platform::Key::Enter);

    CHECK(JonesUiStore_RunStoreScreen(ui, &painter, &balance, aState, 11) == 1);
    CHECK(balance == 40);
    CHECK((std::uint32_t)aState[0] == ((std::uint32_t)MenuIDOf(0) << 16));
}

TEST_CASE("a message box opened by a plus click stops the button repeating")
{
    ScreenTestContext testContext;

    const std::size_t map = 11;
    REQUIRE(JonesUiStore_IsBonusMap(map));
    REQUIRE(JonesUiStore_GetPrice(map) == 2500);

    int aState[kJonesStoreItemCount] = {};
    aState[map] = MakeItemState(true, 0, MenuIDOf(map));
    int balance = 5000;

    StoreRects rects = DrawStoreScreen(balance, aState);
    REQUIRE(rects.plus.size() == kJonesStoreItemCount);

    ui::NullPainter painter(ui::NullPainterDesc{ 8.0f, 16.0f, true });
    ui::Ui ui(painter, testContext.cvars);
    REQUIRE(ui.setViewport(480, 480));
    REQUIRE(ui.setSkin(StoreTestSkin()));
    REQUIRE(JonesUiNavigation_ApplyStyle(ui, true));

    const ui::Rect plus = rects.plus[map];
    testContext.platform.PushMouseMove(plus.x + plus.width * 0.5f,
        plus.y + plus.height * 0.5f);
    testContext.platform.PushMouseButton(platform::MouseButton::Left, true);
    // The bonus map message opens while the button is held; more than the axis initial delay
    // later the cart must still hold one map, not two.
    testContext.platform.PushMarker(500);
    testContext.platform.PushQuit();

    CHECK(JonesUiStore_RunStoreScreen(ui, &painter, &balance, aState, 11) == 2);
    CHECK(balance == 2500);
    CHECK((std::uint32_t)aState[map]
        == (((std::uint32_t)MenuIDOf(map) << 16) | 1u));

    if ( stdBabylonEvents_PeekQuitRequest() )
    {
        static_cast<void>(stdBabylonEvents_TakeQuitRequest());
    }
}

TEST_CASE("WASD moves in the store with Modern and not with Classic")
{
#ifdef J3D_QOL_IMPROVEMENTS
    constexpr bool kQolBuild = true;
#else
    constexpr bool kQolBuild = false;
#endif

    const auto runStore = [](bool bModern, int& numItem0, int& numItem1)
    {
        ScreenTestContext testContext;
        StoreStyleGuard guard;
        sithControl_SetModernKeyboardStyle(bModern);

        ui::NullPainter painter(ui::NullPainterDesc{ 8.0f, 16.0f, true });
        ui::Ui ui(painter, testContext.cvars);
        REQUIRE(ui.setViewport(480, 480));
        REQUIRE(ui.setSkin(StoreTestSkin()));
        REQUIRE(JonesUiNavigation_Apply(ui));

        int aState[kJonesStoreItemCount] = {};
        aState[0] = MakeItemState(true, 0, MenuIDOf(0));
        aState[1] = MakeItemState(true, 0, MenuIDOf(1));
        int balance = 1000;

        // S moves from item 0 to item 1, D buys item 1; Escape then answers Yes to the prompt.
        testContext.platform.PushKey(platform::Key::S);
        testContext.platform.PushKey(platform::Key::D);
        testContext.platform.PushKey(platform::Key::Escape);
        testContext.platform.PushKey(platform::Key::Enter);

        CHECK(JonesUiStore_RunStoreScreen(ui, &painter, &balance, aState, 11) == 2);
        numItem0 = (int)((std::uint32_t)aState[0] & 0xFFFFu);
        numItem1 = (int)((std::uint32_t)aState[1] & 0xFFFFu);
    };

    int modern0 = 0;
    int modern1 = 0;
    runStore(true, modern0, modern1);
    CHECK(modern0 == 0);
    CHECK(modern1 == (kQolBuild ? 1 : 0));

    int classic0 = 0;
    int classic1 = 0;
    runStore(false, classic0, classic1);
    CHECK(classic0 == 0);
    CHECK(classic1 == 0);
}
