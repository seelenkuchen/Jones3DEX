// Added: the logic and command-recording cases of the gameplay HUD overlay host (ADR-0035).
// They drive the host's draw callback with a Null render device and the packaged data file
// system, so the pass structure, widget order and resource lifecycle are checked without a
// window or GPU.
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <Jones3D/Display/JonesHudPrompt.h>
#include <Jones3D/Platform/Babylon/JonesHudOverlay.h>
#include <Jones3D/Platform/Babylon/JonesHudPadIcons.h>
#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdRenderBabylon.h>

#include <babylon/cvars/Registry.h>
#include <babylon/files/FileSystem.h>
#include <babylon/files/SdlFileSystem.h>
#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/NullPlatform.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/NullDevice.h>
#include <babylon/render/Texture.h>
#include <babylon/time/NullClock.h>
#include <babylon/uirender/RenderPainter.h>

namespace
{
    using namespace babylon;
    using babylon::input::DeviceClass;
    using babylon::input::LastDevice;
    using babylon::platform::GamepadType;

    constexpr std::uint32_t kTargetWidth  = 640u;
    constexpr std::uint32_t kTargetHeight = 480u;

    StdRenderBabylonOverlayTarget MakeTarget(std::uint32_t width = kTargetWidth,
        std::uint32_t height = kTargetHeight)
    {
        StdRenderBabylonOverlayTarget target;
        target.format = render::TextureFormat::Bgra8;
        target.width  = width;
        target.height = height;
        return target;
    }

    template <typename T>
    std::size_t CountCommands(const render::CommandList& list)
    {
        std::size_t count = 0;
        for ( const render::Command& command : list.commands() )
        {
            if ( std::holds_alternative<T>(command) )
            {
                ++count;
            }
        }
        return count;
    }

    std::size_t CountCreatedPipelines(const render::NullDevice& device)
    {
        std::size_t count = 0;
        for ( const render::RecordedCommand& command : device.recorded() )
        {
            if ( std::holds_alternative<render::PipelineCreated>(command) )
            {
                ++count;
            }
        }
        return count;
    }

    // A context with one Null render device and the data file system, installed for one case.
    struct OverlayTestContext
    {
        render::NullDevice device;
        std::unique_ptr<files::FileSystem> files;
        time::NullClock clock;
        time::NullClock virtualClock;
        platform::NullPlatform platform;
        cvars::Registry cvars;
        StdBabylonContext context{};

        OverlayTestContext()
        {
            files = files::createSdlFileSystem();
            REQUIRE(files);

            context.pClock          = &clock;
            context.pVirtualClock   = &virtualClock;
            context.pFileSystem     = files.get();
            context.pPlatform       = &platform;
            context.pScriptPlatform = nullptr;
            context.pWindow         = nullptr;
            context.pCvars          = &cvars;
            context.pRenderDevice   = &device;
            context.pAudioDevice    = nullptr;

            stdBabylon_SetContext(&context);
            JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_NONE,
                JONESCONTROL_ACTION_ACTIVATE);
        }

        ~OverlayTestContext()
        {
            JonesHudOverlay_Shutdown();
            stdRenderBabylon_SetPresentOverlay(nullptr, nullptr);
            stdBabylon_SetContext(nullptr);
            JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_NONE,
                JONESCONTROL_ACTION_ACTIVATE);
        }

        OverlayTestContext(const OverlayTestContext&) = delete;
        OverlayTestContext& operator=(const OverlayTestContext&) = delete;
    };

    struct DrawLog;
    DrawLog* g_pLog = nullptr;

    struct DrawLog
    {
        std::vector<std::string> order;
        int resets = 0;

        DrawLog()
        {
            g_pLog = this;
        }

        ~DrawLog()
        {
            g_pLog = nullptr;
        }
    };

    bool WantsTrue()
    {
        return true;
    }

    bool WantsFalse()
    {
        return false;
    }

    void DrawAlpha(JonesHudWidgetFrame& frame)
    {
        if ( g_pLog )
        {
            g_pLog->order.emplace_back("alpha");
        }
        frame.painter.fillRect(ui::Rect{ 0.0f, 0.0f, 10.0f, 10.0f },
            ui::Color{ 1.0f, 0.0f, 0.0f, 1.0f });
    }

    void DrawBeta(JonesHudWidgetFrame& frame)
    {
        if ( g_pLog )
        {
            g_pLog->order.emplace_back("beta");
        }
        frame.painter.fillRect(ui::Rect{ 20.0f, 0.0f, 10.0f, 10.0f },
            ui::Color{ 0.0f, 1.0f, 0.0f, 1.0f });
    }

    void DrawSkipped(JonesHudWidgetFrame& frame)
    {
        (void)frame;
        if ( g_pLog )
        {
            g_pLog->order.emplace_back("skipped");
        }
    }

    void ResetWidgets()
    {
        if ( g_pLog )
        {
            ++g_pLog->resets;
        }
    }

    bool MenuPresentOverlay(void*, render::CommandList&,
        const StdRenderBabylonOverlayTarget&)
    {
        return false;
    }
}

TEST_CASE("the HUD overlay draws nothing when no widget wants to draw")
{
    OverlayTestContext test;
    const JonesHudWidget widgets[] = {
        { &WantsFalse, &DrawAlpha, nullptr },
    };

    render::CommandList list = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(widgets, list, MakeTarget()));
    CHECK(list.commands().empty());
    CHECK(test.device.recorded().empty());

    // A zero-sized target is refused before the widgets are asked.
    render::CommandList zeroList = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(widgets, zeroList, MakeTarget(0u, kTargetHeight)));
    CHECK(zeroList.commands().empty());
}

TEST_CASE("the prompt draws one pass and hides behind a menu overlay")
{
    OverlayTestContext test;
    JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_USE,
        JONESCONTROL_ACTION_ACTIVATE);

    const std::span<const JonesHudWidget> widgets = JonesHudOverlay_WidgetsForTest();
    REQUIRE_FALSE(widgets.empty());

    render::CommandList list = test.device.beginFrame();
    REQUIRE(JonesHudOverlay_DrawForTest(widgets, list, MakeTarget()));
    CHECK(CountCommands<render::BeginPass>(list) == 1u);
    CHECK(CountCommands<render::EndPass>(list) == 1u);
    CHECK(CountCommands<render::Draw>(list) >= 1u);
    CHECK_FALSE(list.inPass());

    // A menu owns the present overlay: the prompt records nothing.
    stdRenderBabylon_SetPresentOverlay(&MenuPresentOverlay, nullptr);
    render::CommandList menuList = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(widgets, menuList, MakeTarget()));
    CHECK(menuList.commands().empty());
    stdRenderBabylon_SetPresentOverlay(nullptr, nullptr);
}

TEST_CASE("the host draws wanting widgets in table order in one pass")
{
    OverlayTestContext test;
    DrawLog log;
    const JonesHudWidget widgets[] = {
        { &WantsTrue, &DrawAlpha, &ResetWidgets },
        { &WantsFalse, &DrawSkipped, &ResetWidgets },
        { &WantsTrue, &DrawBeta, nullptr },
    };

    render::CommandList list = test.device.beginFrame();
    REQUIRE(JonesHudOverlay_DrawForTest(widgets, list, MakeTarget()));
    CHECK(log.order == std::vector<std::string>{ "alpha", "beta" });
    CHECK(CountCommands<render::BeginPass>(list) == 1u);
    CHECK(CountCommands<render::EndPass>(list) == 1u);
    CHECK(CountCommands<render::Draw>(list) >= 1u);
}

TEST_CASE("a changed render device resets the widgets and remakes the resources")
{
    render::NullDevice secondDevice;
    OverlayTestContext test;
    DrawLog log;
    const JonesHudWidget widgets[] = {
        { &WantsTrue, &DrawAlpha, &ResetWidgets },
    };

    render::CommandList firstList = test.device.beginFrame();
    REQUIRE(JonesHudOverlay_DrawForTest(widgets, firstList, MakeTarget()));
    CHECK(log.order == std::vector<std::string>{ "alpha" });
    CHECK(log.resets == 0);
    CHECK(CountCreatedPipelines(test.device) >= 1u);

    // The first device gets no further resources once the context points at the second.
    test.device.clearRecorded();
    test.context.pRenderDevice = &secondDevice;

    render::CommandList secondList = secondDevice.beginFrame();
    REQUIRE(JonesHudOverlay_DrawForTest(widgets, secondList, MakeTarget()));
    CHECK(log.resets == 1);
    CHECK(log.order == std::vector<std::string>{ "alpha", "alpha" });
    CHECK(test.device.recorded().empty());
    CHECK(CountCreatedPipelines(secondDevice) >= 1u);

    // Shutting the host down twice is safe.
    JonesHudOverlay_Shutdown();
    JonesHudOverlay_Shutdown();
}

TEST_CASE("the pad icon set follows the gamepad family")
{
    CHECK(std::string(JonesHudPadIcons_GetSet(
        LastDevice{ DeviceClass::Gamepad, GamepadType::PlayStation })) == "ps5");
    CHECK(std::string(JonesHudPadIcons_GetSet(
        LastDevice{ DeviceClass::Gamepad, GamepadType::Nintendo })) == "switch");
    CHECK(std::string(JonesHudPadIcons_GetSet(
        LastDevice{ DeviceClass::Gamepad, GamepadType::SteamDeck })) == "steamdeck");
    CHECK(std::string(JonesHudPadIcons_GetSet(
        LastDevice{ DeviceClass::Gamepad, GamepadType::Xbox })) == "xbox");
    // A pad SDL could not identify uses the Xbox set.
    CHECK(std::string(JonesHudPadIcons_GetSet(
        LastDevice{ DeviceClass::Gamepad, GamepadType::Unknown })) == "xbox");
}
