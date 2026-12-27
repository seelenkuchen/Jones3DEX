// Added: the D-pad display widget tests. They drive the real host and widget with a Null render
// device, the output-selection scheme and local icon queries, so slot binding, layout, icon
// caching, press edges and the Off/hidden cases need no game files or GPU.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesHudDpad.h>
#include <Jones3D/Display/JonesHudPrompt.h>
#include <Jones3D/Display/JonesHudIconImage.h>
#include <Jones3D/Display/JonesHudIcons.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesHudDpadWidget.h>
#include <Jones3D/Platform/Babylon/JonesHudItemNames.h>
#include <Jones3D/Platform/Babylon/JonesHudOverlay.h>
#include <Jones3D/Platform/Babylon/JonesHudShapes.h>
#include <Jones3D/Platform/Babylon/JonesHudWidget.h>
#include <Jones3D/Platform/Babylon/JonesUiAssets.h>
#include <Jones3D/Platform/Babylon/JonesUiContext.h>

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWeapon.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>
#include <std/Babylon/stdRenderBabylon.h>
#include <std/General/stdControl.h>

#include <babylon/files/FileSystem.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/Keys.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/NullDevice.h>
#include <babylon/ui/Types.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <set>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

extern "C" void JonesUiTest_SetString(const char* pKey, const char* pValue);

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

}

namespace
{
    constexpr std::uint32_t kTargetWidth  = 640u;
    constexpr std::uint32_t kTargetHeight = 480u;

    StdRenderBabylonOverlayTarget MakeTarget()
    {
        StdRenderBabylonOverlayTarget target;
        target.format = render::TextureFormat::Bgra8;
        target.width  = kTargetWidth;
        target.height = kTargetHeight;
        return target;
    }

#ifdef J3D_QOL_IMPROVEMENTS
    struct DpadFontCounter
    {
        int calls = 0;
        babylon::ui::FontId font = 0;
    };

    babylon::ui::FontId DpadCountingLoadFont(void* pUser, int canvasHeight)
    {
        (void)canvasHeight;
        DpadFontCounter* pCounter = static_cast<DpadFontCounter*>(pUser);
        ++pCounter->calls;
        return pCounter->font;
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
#endif

    struct WidgetTest
    {
        SettingsTestContext testContext;
        render::NullDevice device;
        std::unique_ptr<uirender::RenderPainter> painter;
        SithThing playerThing{};
        SithPlayer player{};
        JonesControlsScheme scheme{};

        WidgetTest()
        {
            testContext.context.pRenderDevice = &device;
            painter = std::make_unique<uirender::RenderPainter>(device);

            stdBabylonEvents_Reset();
            ResetIconStub();
            JonesHudDpadWidget_Reset();
            JonesHudDpadWidget_ResetStatsForTest();
            JonesHudDpadWidget_SetSchemeForTest(&scheme);
            sithControl_SetModernGamepadStyle(true);

            sithInventory_ResetGlobals();
            sithWeapon_ResetGlobals();
            sithPlayerControls_g_bCutsceneMode = 0;
            sithTime_g_msecGameTime = 1000;

            playerThing.type = SITH_THING_PLAYER;
            playerThing.thingInfo.actorInfo.pPlayer = &player;
            sithPlayer_g_pLocalPlayerThing = &playerThing;

            REQUIRE(JonesControlSchemes_SetDefaultScheme(&scheme, 4u) == 1);
            JonesHudDpad_SetMode(JONESHUD_DPADMODE_ALWAYS);
            JonesHudDpad_Reset();
            JonesHudDpad_Update();
            REQUIRE(JonesHudDpad_GetOpacity() == J3D_QOL_VALUE(1.0f, 0.0f));
        }

        ~WidgetTest()
        {
            JonesHudOverlay_Shutdown();
            JonesHudDpadWidget_SetSchemeForTest(nullptr);
            JonesHudDpadWidget_Reset();
            painter.reset();
            sithPlayer_g_pLocalPlayerThing = nullptr;
            sithControl_SetModernGamepadStyle(true);
            stdBabylonEvents_Reset();
            ResetIconStub();
        }

        JonesHudDpadState& State()
        {
            return *const_cast<JonesHudDpadState*>(JonesHudDpad_GetState());
        }

        void UseEmptyScheme(void)
        {
            std::memset(&scheme, 0, sizeof(scheme));
        }

        void AddBinding(JonesControlActions action, std::size_t controlId)
        {
            REQUIRE(JonesControlSchemes_AddBinding(&scheme, action, controlId) == 1);
        }

        void GamepadLastDevice(void)
        {
            input::InputState& input = stdBabylonEvents_InputState();
            input.apply(platform::GamepadConnected{ 1u, platform::GamepadType::Xbox });
            input.apply(platform::GamepadButtonChanged{
                1u, platform::GamepadButton::South, true });
            input.apply(platform::GamepadButtonChanged{
                1u, platform::GamepadButton::South, false });
        }

        void KeyboardLastDevice(void)
        {
            input::InputState& input = stdBabylonEvents_InputState();
            const std::chrono::nanoseconds now = std::chrono::seconds(1);
            input.apply(platform::KeyChanged{ 1u, platform::Key::A, true, false }, now);
            input.apply(platform::KeyChanged{ 1u, platform::Key::A, false, false }, now);
        }

        JonesHudWidgetFrame Frame(uirender::RenderPainter& rPainter, float pixelScale)
        {
            JonesHudWidgetFrame frame{
                rPainter,
                testContext.context,
                0,
                640.0f,
                480.0f,
                pixelScale,
                nullptr,
                nullptr,
            };
            return frame;
        }

        void FillAllSlots(void)
        {
            State() = JonesHudDpadState{};
            State().lighter.inventoryId = 13;
            State().lighter.bAvailable = true;
            State().health.inventoryId = 39;
            State().health.count = 3;
            State().health.bAvailable = true;
            State().previousWeapon.inventoryId = 3;
            State().previousWeapon.bAvailable = true;
            State().nextWeapon.inventoryId = 5;
            State().nextWeapon.bAvailable = true;
            State().weaponInHand.inventoryId = 5;
            State().weaponInHand.bAvailable = true;
        }
    };

#ifdef J3D_QOL_IMPROVEMENTS
    const std::size_t kPadUp    = STDCONTROL_JOYSTICK_GETPOVUP(0, 0);
    const std::size_t kPadRight = STDCONTROL_JOYSTICK_GETPOVRIGHT(0, 0);
    const std::size_t kPadDown  = STDCONTROL_JOYSTICK_GETPOVDOWN(0, 0);
    const std::size_t kPadLeft  = STDCONTROL_JOYSTICK_GETPOVLEFT(0, 0);
    const std::size_t kPadSouth = STDCONTROL_JOYSTICK_GETBUTTON(0, 0);
#endif
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST_CASE("the D-pad widget draws nothing when Off or hidden")
{
    WidgetTest test;
    test.GamepadLastDevice();
    JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_NONE,
        JONESCONTROL_ACTION_ACTIVATE);

    // Off mode: no draw pass and no icon request.
    JonesHudDpad_SetMode(JONESHUD_DPADMODE_OFF);
    g_iconStub.requests = 0;
    CHECK_FALSE(JonesHudDpadWidget_WantsDraw());
    CHECK(g_iconStub.requests == 0u);
    render::CommandList offList = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(JonesHudOverlay_WidgetsForTest(), offList,
        MakeTarget()));
    CHECK(offList.commands().empty());

    // A hidden player (dying) also records nothing.
    JonesHudDpad_SetMode(JONESHUD_DPADMODE_ALWAYS);
    test.playerThing.flags = (SithThingFlag)(test.playerThing.flags | SITH_TF_DYING);
    JonesHudDpad_Update();
    CHECK(JonesHudDpad_GetOpacity() == 0.0f);
    CHECK_FALSE(JonesHudDpadWidget_WantsDraw());
    render::CommandList hiddenList = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(JonesHudOverlay_WidgetsForTest(), hiddenList,
        MakeTarget()));
    CHECK(hiddenList.commands().empty());
}

TEST_CASE("the default Modern bindings fill the four direction slots")
{
    WidgetTest test;
    test.GamepadLastDevice();
    JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_NONE,
        JONESCONTROL_ACTION_ACTIVATE);

    JonesHudDpadWidgetSlotForTest aSlots[5];
    const std::size_t count = JonesHudDpadWidget_DescribeForTest(640.0f, 1.0f, aSlots, 5u);
    REQUIRE(count == 5u);

    CHECK(aSlots[0].slot == 0);
    CHECK(aSlots[0].action == -1);
    for ( std::size_t i = 1u; i < count; ++i )
    {
        CHECK(aSlots[i].slot >= 1);
        CHECK(aSlots[i].slot <= 4);
    }

    int aActionSlot[4] = { -1, -1, -1, -1 };
    for ( std::size_t i = 0; i < count; ++i )
    {
        if ( aSlots[i].action >= 0 && aSlots[i].action < 4 )
        {
            aActionSlot[aSlots[i].action] = aSlots[i].slot;
        }
    }
    CHECK(aActionSlot[0] == 1); // lighter: up
    CHECK(aActionSlot[1] == 3); // health: down
    CHECK(aActionSlot[2] == 4); // previous weapon: left
    CHECK(aActionSlot[3] == 2); // next weapon: right

    // Layout and whole-pixel rectangles.
    CHECK(aSlots[0].slotRect.x == 561.0f);
    CHECK(aSlots[0].slotRect.y == 408.0f);
    CHECK(aSlots[0].slotRect.width == 25.0f);
    CHECK(aSlots[0].iconRect.width == 21.0f);
    CHECK(aSlots[1].slotRect.width == 20.0f);
    CHECK(aSlots[1].iconRect.width == 16.0f);
    for ( std::size_t i = 0; i < count; ++i )
    {
        CHECK(aSlots[i].slotRect.x == std::round(aSlots[i].slotRect.x));
        CHECK(aSlots[i].slotRect.y == std::round(aSlots[i].slotRect.y));
        CHECK(aSlots[i].slotRect.width == std::round(aSlots[i].slotRect.width));
        CHECK(aSlots[i].slotRect.height == std::round(aSlots[i].slotRect.height));
        CHECK(aSlots[i].iconRect.x == std::round(aSlots[i].iconRect.x));
        CHECK(aSlots[i].iconRect.y == std::round(aSlots[i].iconRect.y));
    }

    // The outer slots keep 32 units to the right edge and 25 below the bottom edge.
    float rightEdge = 0.0f;
    float bottomEdge = 0.0f;
    for ( std::size_t i = 0; i < count; ++i )
    {
        rightEdge = std::max(rightEdge, aSlots[i].slotRect.x + aSlots[i].slotRect.width);
        bottomEdge = std::max(bottomEdge, aSlots[i].slotRect.y + aSlots[i].slotRect.height);
    }
    CHECK(rightEdge == 640.0f - 32.0f);
    CHECK(bottomEdge == 480.0f - 25.0f);

    CHECK(JonesHudDpadWidget_WantsDraw());
    render::CommandList list = test.device.beginFrame();
    REQUIRE(JonesHudOverlay_DrawForTest(JonesHudOverlay_WidgetsForTest(), list, MakeTarget()));
    CHECK(CountCommands<render::BeginPass>(list) == 1u);
    CHECK(CountCommands<render::EndPass>(list) == 1u);
    CHECK(CountCommands<render::Draw>(list) >= 5u);
}

TEST_CASE("an action moved to another button leaves its slot out")
{
    WidgetTest test;
    test.UseEmptyScheme();
    test.AddBinding(JONESCONTROL_ACTION_TOGGLELIGHT, kPadUp);
    test.AddBinding(JONESCONTROL_ACTION_HEALTH, kPadDown);
    test.AddBinding(JONESCONTROL_ACTION_PREVWEAPON, kPadLeft);
    test.AddBinding(JONESCONTROL_ACTION_NEXTWEAPON, kPadSouth);
    test.GamepadLastDevice();

    JonesHudDpadWidgetSlotForTest aSlots[5];
    const std::size_t count = JonesHudDpadWidget_DescribeForTest(640.0f, 1.0f, aSlots, 5u);
    REQUIRE(count == 4u);
    for ( std::size_t i = 0; i < count; ++i )
    {
        CHECK(aSlots[i].action != 3); // next weapon on South is not a D-pad slot
        CHECK(aSlots[i].slot != 2);
    }
}

TEST_CASE("two swapped actions follow their D-pad directions")
{
    WidgetTest test;
    test.UseEmptyScheme();
    test.AddBinding(JONESCONTROL_ACTION_TOGGLELIGHT, kPadDown);
    test.AddBinding(JONESCONTROL_ACTION_HEALTH, kPadUp);
    test.GamepadLastDevice();

    JonesHudDpadWidgetSlotForTest aSlots[5];
    const std::size_t count = JonesHudDpadWidget_DescribeForTest(640.0f, 1.0f, aSlots, 5u);
    REQUIRE(count == 3u);

    int aActionSlot[4] = { -1, -1, -1, -1 };
    for ( std::size_t i = 0; i < count; ++i )
    {
        if ( aSlots[i].action >= 0 )
        {
            aActionSlot[aSlots[i].action] = aSlots[i].slot;
        }
    }
    CHECK(aActionSlot[0] == 3); // lighter: down
    CHECK(aActionSlot[1] == 1); // health: up
}

TEST_CASE("the keyboard as last device draws nothing and requests no icons")
{
    WidgetTest test;
    test.KeyboardLastDevice();
    g_iconStub.requests = 0;
    JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_NONE,
        JONESCONTROL_ACTION_ACTIVATE);

    CHECK_FALSE(JonesHudDpadWidget_WantsDraw());
    CHECK(g_iconStub.requests == 0u);

    render::CommandList list = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(JonesHudOverlay_WidgetsForTest(), list,
        MakeTarget()));
    CHECK(list.commands().empty());
}

TEST_CASE("the icon request follows the mode, gamepad and Modern style")
{
    WidgetTest test;
    test.GamepadLastDevice();

    g_iconStub.requests = 0;
    CHECK(JonesHudDpadWidget_WantsDraw());
    CHECK(g_iconStub.requests == 1u);

    JonesHudDpad_SetMode(JONESHUD_DPADMODE_OFF);
    g_iconStub.requests = 0;
    CHECK_FALSE(JonesHudDpadWidget_WantsDraw());
    CHECK(g_iconStub.requests == 0u);

    JonesHudDpad_SetMode(JONESHUD_DPADMODE_ALWAYS);
    sithControl_SetModernGamepadStyle(false);
    g_iconStub.requests = 0;
    CHECK_FALSE(JonesHudDpadWidget_WantsDraw());
    CHECK(g_iconStub.requests == 0u);
    sithControl_SetModernGamepadStyle(true);

    test.KeyboardLastDevice();
    g_iconStub.requests = 0;
    CHECK_FALSE(JonesHudDpadWidget_WantsDraw());
    CHECK(g_iconStub.requests == 0u);
}

TEST_CASE("the widget makes its images once and remakes them on changes")
{
    WidgetTest test;
    test.GamepadLastDevice();
    test.FillAllSlots();
    g_iconStub.ids = { 3, 5, 13, 39 };
    g_iconStub.generation = 1;

    JonesHudWidgetFrame frame = test.Frame(*test.painter, 1.0f);
    JonesHudDpadWidget_Prepare(frame);
    const std::size_t madeOnce = JonesHudDpadWidget_ImagesMadeForTest();
    CHECK(madeOnce >= 6u);
    CHECK(JonesHudDpadWidget_ImagesReleasedForTest() == 0u);

    // The same frame and generation add no more images and release none.
    JonesHudDpadWidget_Prepare(frame);
    CHECK(JonesHudDpadWidget_ImagesMadeForTest() == madeOnce);
    CHECK(JonesHudDpadWidget_ImagesReleasedForTest() == 0u);

    JonesHudDpadWidgetSlotForTest aSlots[5];
    REQUIRE(JonesHudDpadWidget_DescribeForTest(640.0f, 1.0f, aSlots, 5u) == 5u);
    for ( std::size_t i = 0; i < 5u; ++i )
    {
        CHECK(aSlots[i].bHasIcon);
        CHECK_FALSE(aSlots[i].bShowName);
    }

    // A pixel-size change releases the old images and makes new ones.
    const std::size_t releasedBeforeSize = JonesHudDpadWidget_ImagesReleasedForTest();
    frame.pixelScale = 2.0f;
    JonesHudDpadWidget_Prepare(frame);
    CHECK(JonesHudDpadWidget_ImagesReleasedForTest() > releasedBeforeSize);
    CHECK(JonesHudDpadWidget_ImagesMadeForTest() > madeOnce);
    const std::size_t madeAfterSize = JonesHudDpadWidget_ImagesMadeForTest();
    const std::size_t releasedAfterSize = JonesHudDpadWidget_ImagesReleasedForTest();
    JonesHudDpadWidget_Prepare(frame);
    CHECK(JonesHudDpadWidget_ImagesMadeForTest() == madeAfterSize);
    CHECK(JonesHudDpadWidget_ImagesReleasedForTest() == releasedAfterSize);

    // A new icon generation releases the silhouettes and makes them again.
    ++g_iconStub.generation;
    JonesHudDpadWidget_Prepare(frame);
    CHECK(JonesHudDpadWidget_ImagesReleasedForTest() > releasedAfterSize);
    CHECK(JonesHudDpadWidget_ImagesMadeForTest() > madeAfterSize);
    const std::size_t madeAfterGeneration = JonesHudDpadWidget_ImagesMadeForTest();

    // pfReset only forgets the ids; the host destroys the old painter's textures.
    const std::size_t releasedBeforeReset = JonesHudDpadWidget_ImagesReleasedForTest();
    JonesHudDpadWidget_Reset();
    CHECK(JonesHudDpadWidget_ImagesReleasedForTest() == releasedBeforeReset);

    render::NullDevice secondDevice;
    uirender::RenderPainter secondPainter(secondDevice);
    JonesHudWidgetFrame secondFrame = test.Frame(secondPainter, 2.0f);
    JonesHudDpadWidget_Prepare(secondFrame);
    CHECK(JonesHudDpadWidget_ImagesReleasedForTest() == releasedBeforeReset);
    CHECK(JonesHudDpadWidget_ImagesMadeForTest() > madeAfterGeneration);
}

TEST_CASE("a missing icon shows its name only after a finished set exists")
{
    WidgetTest test;
    test.GamepadLastDevice();
    test.FillAllSlots();

    // No set has been made yet: the slots have no name to show.
    g_iconStub.ids.clear();
    g_iconStub.generation = 0;
    JonesHudWidgetFrame frame = test.Frame(*test.painter, 1.0f);
    JonesHudDpadWidget_Prepare(frame);

    JonesHudDpadWidgetSlotForTest aSlots[5];
    REQUIRE(JonesHudDpadWidget_DescribeForTest(640.0f, 1.0f, aSlots, 5u) == 5u);
    for ( std::size_t i = 0; i < 5u; ++i )
    {
        CHECK_FALSE(aSlots[i].bHasIcon);
        CHECK_FALSE(aSlots[i].bShowName);
    }

    // A finished set with every item except the health item names only that slot.
    g_iconStub.ids = { 3, 5, 13 };
    g_iconStub.generation = 1;
    JonesHudDpadWidget_Prepare(frame);
    REQUIRE(JonesHudDpadWidget_DescribeForTest(640.0f, 1.0f, aSlots, 5u) == 5u);
    for ( std::size_t i = 0; i < 5u; ++i )
    {
        if ( aSlots[i].action == 1 )
        {
            CHECK_FALSE(aSlots[i].bHasIcon);
            CHECK(aSlots[i].bShowName);
        }
        else
        {
            CHECK(aSlots[i].bHasIcon);
            CHECK_FALSE(aSlots[i].bShowName);
        }
    }
}

TEST_CASE("a D-pad press wakes the faded widget")
{
    WidgetTest test;
    test.GamepadLastDevice();
    JonesHudDpad_SetMode(JONESHUD_DPADMODE_FADE);
    JonesHudDpad_Reset();
    JonesHudDpad_SetMode(JONESHUD_DPADMODE_FADE);
    sithTime_g_msecGameTime = 1000;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 1120;
    JonesHudDpad_Update();
    REQUIRE(JonesHudDpad_GetOpacity() == 1.0f);

    // Rests at the health indicator's level and stays visible there.
    sithTime_g_msecGameTime = 5000;
    JonesHudDpad_Update();
    REQUIRE(JonesHudDpad_GetOpacity() == 0.65f);
    CHECK(JonesHudDpadWidget_WantsDraw());

    // A D-pad edge reports the press and the next frame fades back to full.
    input::InputState& input = stdBabylonEvents_InputState();
    input.apply(platform::GamepadButtonChanged{ 1u, platform::GamepadButton::DpadDown, true });
    sithTime_g_msecGameTime = 5000;
    CHECK(JonesHudDpadWidget_WantsDraw());
    CHECK(JonesHudDpad_GetOpacity() == 0.65f);
    sithTime_g_msecGameTime = 5120;
    JonesHudDpad_Update();
    CHECK(JonesHudDpad_GetOpacity() == 1.0f);
    CHECK(JonesHudDpadWidget_WantsDraw());
    input.apply(platform::GamepadButtonChanged{ 1u, platform::GamepadButton::DpadDown, false });
}

TEST_CASE("the D-pad widget loads its text font in Prepare and Draw loads nothing")
{
    WidgetTest test;
    test.GamepadLastDevice();
    test.FillAllSlots();
    g_iconStub.ids = { 3, 5, 13 };
    g_iconStub.generation = 1;

    DpadFontCounter counter;
    counter.font = JonesUiAssets_LoadFont(*test.painter, *test.testContext.pFileSystem,
        "fonts/Jost[wght].ttf", 10.0f);
    REQUIRE(counter.font != 0);

    JonesHudWidgetFrame frame = test.Frame(*test.painter, 1.0f);
    frame.font = counter.font;
    frame.pfLoadFont = &DpadCountingLoadFont;
    frame.pFontUser = &counter;

    JonesHudDpadWidget_Prepare(frame);
    CHECK(counter.calls == 1);
    const int callsAfterPrepare = counter.calls;
    JonesHudDpadWidget_Draw(frame);
    CHECK(counter.calls == callsAfterPrepare);

    // pfReset forgets the cached font id, so the next Prepare loads it again.
    JonesHudDpadWidget_Reset();
    JonesHudDpadWidget_Prepare(frame);
    CHECK(counter.calls == callsAfterPrepare + 1);
}
TEST_CASE("the poison kit has its icon and falls back to its string-table name")
{
    WidgetTest test;
    test.GamepadLastDevice();
    test.FillAllSlots();
    test.State().health.inventoryId = SITHHEALTHCHOICE_POISONKIT;
    test.State().health.count = 2;

    g_iconStub.ids = { 3, 5, 13, SITHHEALTHCHOICE_POISONKIT };
    g_iconStub.generation = 1;
    JonesHudWidgetFrame frame = test.Frame(*test.painter, 1.0f);
    JonesHudDpadWidget_Prepare(frame);

    JonesHudDpadWidgetSlotForTest aSlots[5];
    REQUIRE(JonesHudDpadWidget_DescribeForTest(640.0f, 1.0f, aSlots, 5u) == 5u);
    for ( std::size_t i = 0; i < 5u; ++i )
    {
        if ( aSlots[i].action == 1 )
        {
            CHECK(aSlots[i].inventoryId == SITHHEALTHCHOICE_POISONKIT);
            CHECK(aSlots[i].bHasIcon);
            CHECK_FALSE(aSlots[i].bShowName);
        }
    }

    // A finished set without the kit's icon names the health slot from the string table.
    g_iconStub.ids = { 3, 5, 13 };
    g_iconStub.generation = 2;
    JonesUiTest_SetString("JONES_STR_INV_VENOM", "Giftkit");
    JonesHudDpadWidget_Prepare(frame);
    REQUIRE(JonesHudDpadWidget_DescribeForTest(640.0f, 1.0f, aSlots, 5u) == 5u);
    for ( std::size_t i = 0; i < 5u; ++i )
    {
        if ( aSlots[i].action == 1 )
        {
            CHECK_FALSE(aSlots[i].bHasIcon);
            CHECK(aSlots[i].bShowName);
        }
    }
    CHECK(std::string(JonesHudItemNames_GetKey(SITHHEALTHCHOICE_POISONKIT))
        == "JONES_STR_INV_VENOM");
    CHECK(JonesUiContext_ResolveString("JONES_STR_INV_VENOM") == "Giftkit");
    JonesUiTest_SetString(nullptr, nullptr);
}

#else
TEST_CASE("in a non-QOL build the D-pad display is locked off and draws nothing")
{
    WidgetTest test;
    test.GamepadLastDevice();
    JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_NONE,
        JONESCONTROL_ACTION_ACTIVATE);

    JonesHudDpad_SetMode(JONESHUD_DPADMODE_FADE);
    CHECK(JonesHudDpad_GetMode() == JONESHUD_DPADMODE_OFF);
    JonesHudDpad_Update();
    CHECK(JonesHudDpad_GetOpacity() == 0.0f);

    JonesHudDpad_SetMode(JONESHUD_DPADMODE_ALWAYS);
    CHECK(JonesHudDpad_GetMode() == JONESHUD_DPADMODE_OFF);
    JonesHudDpad_Reset();
    JonesHudDpad_Update();
    CHECK(JonesHudDpad_GetOpacity() == 0.0f);

    const auto isEmpty = [](const JonesHudDpadSlot& slot)
    {
        return slot.assignedInventoryId == 0 && slot.inventoryId == 0 && slot.count == 0
            && !slot.bAvailable && !slot.bInHand;
    };
    const JonesHudDpadState& state = test.State();
    CHECK(isEmpty(state.lighter));
    CHECK(isEmpty(state.health));
    CHECK(isEmpty(state.previousWeapon));
    CHECK(isEmpty(state.nextWeapon));
    CHECK(isEmpty(state.weaponInHand));

    g_iconStub.requests = 0;
    CHECK_FALSE(JonesHudDpadWidget_WantsDraw());
    CHECK(g_iconStub.requests == 0u);
    render::CommandList emptyList = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(JonesHudOverlay_WidgetsForTest(), emptyList,
        MakeTarget()));
    CHECK(emptyList.commands().empty());

    test.FillAllSlots();
    g_iconStub.requests = 0;
    CHECK_FALSE(JonesHudDpadWidget_WantsDraw());
    CHECK(g_iconStub.requests == 0u);
    render::CommandList filledList = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(JonesHudOverlay_WidgetsForTest(), filledList,
        MakeTarget()));
    CHECK(filledList.commands().empty());
}
#endif
