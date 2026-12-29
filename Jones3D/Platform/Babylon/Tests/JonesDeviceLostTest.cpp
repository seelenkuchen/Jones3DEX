// Added: what the player gets when the graphics card is lost: one message, in the menu language, and
// a run that ends. A Null device loses itself where a case wants it; the platform records its boxes.
#include <doctest.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <babylon/cvars/Registry.h>
#include <babylon/platform/NullPlatform.h>
#include <babylon/platform/Window.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/NullDevice.h>
#include <babylon/time/NullClock.h>
#include <babylon/ui/NullPainter.h>
#include <babylon/ui/Screen.h>
#include <babylon/ui/Ui.h>

#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Platform/Babylon/JonesDeviceLost.h>
#include <Jones3D/Platform/Babylon/JonesUiModal.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/std.h>
#include <std/General/stdPlatform.h>

#include <wkernel/wkernel.h>

namespace
{
    using namespace babylon;

    // The Null platform with the message boxes kept instead of logged.
    class BoxPlatform final : public platform::Platform
    {
    public:
        std::unique_ptr<platform::Window> createWindow(const platform::WindowDesc& desc) override
        {
            return m_null.createWindow(desc);
        }

        std::optional<platform::Event> pollEvent() override
        {
            return m_null.pollEvent();
        }

        bool showMessageBox(std::string_view title, std::string_view text) override
        {
            boxes.emplace_back(title, text);
            return true;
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

        std::vector<std::pair<std::string, std::string>> boxes;

    private:
        platform::NullPlatform m_null;
    };

    // A windowed run's context on a device that can lose itself.
    struct LostRun
    {
        time::NullClock clock;
        time::NullClock virtualClock;
        BoxPlatform platform;
        std::unique_ptr<platform::Window> pWindow;
        cvars::Registry cvars;
        std::unique_ptr<render::NullDevice> pDevice = render::createNullDevice();
        StdBabylonContext context{};
        tHostServices hostServices{};
        tHostServices* pPrevHostServices = std_g_pHS;

        LostRun()
        {
            pWindow = platform.createWindow({ "device lost test", { 640, 480 }, false });
            REQUIRE(pWindow);
            context.pClock        = &clock;
            context.pVirtualClock = &virtualClock;
            context.pPlatform     = &platform;
            context.pWindow       = pWindow.get();
            context.pCvars        = &cvars;
            context.pRenderDevice = pDevice.get();
            stdBabylon_SetContext(&context);
            stdPlatform_InitServices(&hostServices);
            std_g_pHS = &hostServices;
            stdBabylonEvents_Reset();
            JonesDeviceLost_ResetForTest();
            JonesUiText_SetLanguage(JonesUiLanguage::English);
        }

        ~LostRun()
        {
            JonesUiText_SetLanguage(JonesUiLanguage::English);
            JonesDeviceLost_ResetForTest();
            stdBabylonEvents_Reset();
            std_g_pHS = pPrevHostServices;
            stdBabylon_SetContext(nullptr);
        }

        bool present()
        {
            render::CommandList list = pDevice->beginFrame();
            return pDevice->submit(list);
        }

        void lose()
        {
            pDevice->loseAt(render::DriverCall::Submit);
            CHECK_FALSE(present());
        }
    };
}

TEST_CASE("the lost graphics card message has the player's language and the log's path")
{
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    JonesDeviceLostMessage message = JonesDeviceLost_GetGameMessage("/home/x/JonesLog.txt");
    CHECK(message.title == "Graphics card problem");
    CHECK(message.text ==
        "The graphics card stopped responding, so the game has to close.\n\n"
        "Progress since your last save is lost.\n\n"
        "A log of this run is in:\n/home/x/JonesLog.txt");
    message = JonesDeviceLost_GetGameMessage("");
    CHECK(message.text ==
        "The graphics card stopped responding, so the game has to close.\n\n"
        "Progress since your last save is lost.");
    CHECK(JonesDeviceLost_GetGameMessage(nullptr).text == message.text);

    JonesUiText_SetLanguage(JonesUiLanguage::German);
    message = JonesDeviceLost_GetGameMessage("C:\\Spiele\\JonesLog.txt");
    CHECK(message.title == "Problem mit der Grafikkarte");
    CHECK(message.text ==
        "Die Grafikkarte reagiert nicht mehr. Das Spiel muss deshalb beendet werden.\n\n"
        "Der Fortschritt seit dem letzten Speichern geht verloren.\n\n"
        "Das Protokoll dieses Spiellaufs liegt hier:\nC:\\Spiele\\JonesLog.txt");

    // The setup is English in every language, and has no progress to lose.
    message = JonesDeviceLost_GetSetupMessage("");
    CHECK(message.title == "Graphics card problem");
    CHECK(message.text ==
        "The graphics card stopped responding, so the setup has to close.\n\n"
        "Start the game again to repeat the setup.");
    JonesUiText_SetLanguage(JonesUiLanguage::English);
}

TEST_CASE("without a lost graphics card there is nothing to report")
{
    LostRun run;
    CHECK(run.present());
    CHECK_FALSE(JonesDeviceLost_Report());
    CHECK(run.platform.boxes.empty());
    CHECK(wkernel_PeekProcessEvents() == 0);
}

TEST_CASE("a graphics card lost in the game ends the loop with one message")
{
    LostRun run;
    REQUIRE(run.pWindow->setFullscreen(true));
    run.pDevice->loseAt(render::DriverCall::Submit, 5);
    // The windowed loop of JonesBabylon.c: a frame, then the window's events.
    int numFrames = 0;
    do
    {
        ++numFrames;
        static_cast<void>(run.present());
    }
    while ( wkernel_PeekProcessEvents() == 0 && numFrames < 100 );
    CHECK(numFrames == 6);

    const std::uint64_t driverCalls = run.pDevice->driverCalls();
    CHECK(JonesDeviceLost_Report());
    CHECK(JonesDeviceLost_Report());
    REQUIRE(run.platform.boxes.size() == 1);
    CHECK(run.platform.boxes[0].first == "Graphics card problem");
    CHECK(run.platform.boxes[0].second == JonesDeviceLost_GetGameMessage("").text);
    CHECK_FALSE(run.pWindow->fullscreen());   // the box could have been behind it
    CHECK(run.pDevice->driverCalls() == driverCalls);
}

TEST_CASE("a graphics card lost in a menu closes every menu and then the game")
{
    LostRun run;
    ui::NullPainter painter;
    cvars::Registry cvars;
    ui::Ui ui(painter, cvars);
    ui::Screen screen;
    screen.title      = "Pause";
    screen.widgets    = { ui::Button{ "OK", 1, true } };
    screen.backResult = 2;
    const auto identity = [](ui::ResultCode code) { return (int)code; };

    run.lose();
    for ( int i = 0; i < 3; ++i )
    {
        CHECK(JonesUiModal_Run(ui, &painter, screen, identity) == 2);
        CHECK(ui.screenCount() == 0u);
    }
    CHECK(wkernel_PeekProcessEvents() == 1);

    CHECK(JonesDeviceLost_Report());
    CHECK(run.platform.boxes.size() == 1);
}

TEST_CASE("errors that follow the loss show no box of their own")
{
    LostRun run;
    run.lose();
    CHECK(jonesConfig_ShowMessageDialog(nullptr, "Error", "The level can't be opened.", 0) == 2);
    CHECK(jonesConfig_ShowDialogInsertCD(nullptr, 1) == 2);
    CHECK(run.platform.boxes.empty());
}

TEST_CASE("a headless run reports the loss without a box")
{
    LostRun run;
    run.context.pWindow = nullptr;
    run.lose();
    CHECK(JonesDeviceLost_Report());
    CHECK(run.platform.boxes.empty());
}

TEST_CASE("the setup's report is one box")
{
    BoxPlatform platform;
    JonesDeviceLost_ReportSetup(platform);
    REQUIRE(platform.boxes.size() == 1);
    CHECK(platform.boxes[0].second == JonesDeviceLost_GetSetupMessage("").text);
}
