// Added: the weapon wheel widget tests. They drive the real host and widget with a Null render
// device, the local item icon stub and a NullClock, so geometry, image preloading, fading, place
// state and the closed-wheel host behavior need no game files or GPU.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesHudPrompt.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesHudOverlay.h>
#include <Jones3D/Platform/Babylon/JonesHudWidget.h>
#include <Jones3D/Platform/Babylon/JonesUiAssets.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelWidget.h>

#include <sith/types.h>

#include <std/Babylon/stdBabylonEvents.h>
#include <std/Babylon/stdRenderBabylon.h>

#include <babylon/render/CommandList.h>
#include <babylon/render/NullDevice.h>
#include <babylon/ui/NullPainter.h>
#include <babylon/uirender/RenderPainter.h>

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

extern "C" void JonesUiTest_SetString(const char* pKey, const char* pValue);

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

    constexpr std::uint32_t kTargetWidth  = 640u;
    constexpr std::uint32_t kTargetHeight = 480u;

    const SithWeaponId kPlaceWeapons[JONESWEAPONWHEEL_NUMPLACES] = {
        SITHWEAPON_WHIP, SITHWEAPON_PISTOL, SITHWEAPON_TOKAREV, SITHWEAPON_MAUSER,
        SITHWEAPON_SIMONOV, SITHWEAPON_SUBMACHINE, SITHWEAPON_SHOTGUN, SITHWEAPON_BAZOOKA,
        SITHWEAPON_GRENADE, SITHWEAPON_SATCHEL, SITHWEAPON_MACHETE, SITHWEAPON_FISTS,
    };

    StdRenderBabylonOverlayTarget MakeTarget()
    {
        StdRenderBabylonOverlayTarget target;
        target.format = render::TextureFormat::Bgra8;
        target.width  = kTargetWidth;
        target.height = kTargetHeight;
        return target;
    }

    struct LoadFontCounter
    {
        int calls = 0;
        babylon::ui::FontId font = 0;
    };

    babylon::ui::FontId CountingLoadFont(void* pUser, int canvasHeight)
    {
        (void)canvasHeight;
        LoadFontCounter* pCounter = static_cast<LoadFontCounter*>(pUser);
        ++pCounter->calls;
        return pCounter->font;
    }

    class FixedFontPainter final : public babylon::ui::Painter
    {
    public:
        babylon::ui::Size measureText(babylon::ui::FontId font,
            std::string_view text) const override
        {
            return babylon::ui::Size{ static_cast<float>(text.size()) * 10.0f,
                font == 1u ? 28.0f : 21.0f };
        }
        void fillRect(const babylon::ui::Rect&, const babylon::ui::Color&) override {}
        void drawImage(babylon::ui::ImageId, const babylon::ui::Rect&) override {}
        void drawText(babylon::ui::FontId, std::string_view, const babylon::ui::Rect&,
            babylon::ui::TextAlign, const babylon::ui::Color&) override {}
        void pushClip(const babylon::ui::Rect&) override {}
        void popClip() override {}
    };

    struct WheelTest
    {
        SettingsTestContext testContext;
        render::NullDevice device;
        std::unique_ptr<uirender::RenderPainter> painter;

        WheelTest()
        {
            testContext.context.pRenderDevice = &device;
            painter = std::make_unique<uirender::RenderPainter>(device);

            stdBabylonEvents_Reset();
            ResetIconStub();
            JonesUiText_SetLanguage(JonesUiLanguage::English);
            JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_NONE,
                JONESCONTROL_ACTION_ACTIVATE);
            JonesWeaponWheelGame_Reset();
            JonesWeaponWheelGame_SetActiveForTest(false, false);
            JonesWeaponWheelWidget_Reset();
            JonesWeaponWheelWidget_ResetStatsForTest();
            static_cast<void>(testContext.clock.advance(std::chrono::milliseconds(1000)));
        }

        ~WheelTest()
        {
            JonesHudOverlay_Shutdown();
            JonesWeaponWheelWidget_Reset();
            JonesWeaponWheelGame_Reset();
            JonesWeaponWheelGame_SetActiveForTest(false, false);
            JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_NONE,
                JONESCONTROL_ACTION_ACTIVATE);
            ResetIconStub();
            stdBabylonEvents_Reset();
            painter.reset();
        }

        void AdvanceMs(int msec)
        {
            static_cast<void>(testContext.clock.advance(std::chrono::milliseconds(msec)));
        }

        JonesWeaponWheelState& State()
        {
            return *const_cast<JonesWeaponWheelState*>(JonesWeaponWheelGame_GetState());
        }

        JonesWeaponWheelSnapshot& Snapshot()
        {
            return *const_cast<JonesWeaponWheelSnapshot*>(
                JonesWeaponWheelGame_GetSnapshot());
        }

        void ResetWorld()
        {
            State() = JonesWeaponWheelState{};
            State().pointedPlace = -1;
            Snapshot() = JonesWeaponWheelSnapshot{};
            Snapshot().pointedPlace = -1;
        }

        void OpenWheel(int pointedPlace)
        {
            State().bOpen = true;
            State().pointedPlace = pointedPlace;
            State().bHasPointed = true;
            Snapshot().bValid = true;
            Snapshot().pointedPlace = pointedPlace;
            // A frame runs on the opening frame, as the HUD host calls WantsDraw every frame.
            (void)JonesWeaponWheelWidget_WantsDraw();
        }

        void SetPlace(int place, bool bFound, bool bUsable, bool bDisabled, int count)
        {
            JonesWeaponWheelPlaceSnapshot& item = Snapshot().aPlaces[place];
            item.bFound = bFound;
            item.bUsable = bUsable;
            item.bDisabled = bDisabled;
            item.count = count;
        }

        void SetAllPlacesFoundUsable(void)
        {
            for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
            {
                SetPlace(i, true, true, false, JONESWEAPONWHEEL_COUNT_NONE);
            }
        }

        void SetAllIcons(std::uint32_t generation = 1u)
        {
            ResetIconStub();
            for ( int place = 0; place < JONESWEAPONWHEEL_NUMPLACES; ++place )
            {
                g_iconStub.ids.insert(static_cast<int>(kPlaceWeapons[place]));
            }
            g_iconStub.generation = generation;
        }

        JonesHudWidgetFrame MakeFrame(float pixelScale = 1.0f, float canvasWidth = 640.0f)
        {
            JonesHudWidgetFrame frame{
                *painter,
                testContext.context,
                0,
                canvasWidth,
                480.0f,
                pixelScale,
                nullptr,
                nullptr,
            };
            return frame;
        }

        void PrepareAll(JonesHudWidgetFrame& frame, int maxSteps = 80)
        {
            std::size_t previous = JonesWeaponWheelWidget_ImagesMadeForTest();
            for ( int step = 0; step < maxSteps; ++step )
            {
                JonesWeaponWheelWidget_Prepare(frame);
                const std::size_t made = JonesWeaponWheelWidget_ImagesMadeForTest();
                if ( made == previous )
                {
                    break;
                }
                previous = made;
            }
        }
    };
}

TEST_CASE("the wheel layout has twelve ordered whole-pixel segments inside the canvas")
{
    WheelTest test;
    test.SetAllPlacesFoundUsable();
    test.OpenWheel(3);

    const int aLines[] = { 480, 1080, 1440, 2160 };
    for ( int lines : aLines )
    {
        const float pixelScale = static_cast<float>(lines) / 480.0f;
        for ( int aspect = 0; aspect < 2; ++aspect )
        {
            // Whole pixels at 16:9 and at the 4:3 canvas where nothing may leave the frame.
            const float targetWidth = aspect == 0
                ? std::round(16.0f * lines / 9.0f) : 640.0f * pixelScale;
            const float canvasWidth = targetWidth / pixelScale;
            JonesWeaponWheelSegmentForTest aSegments[JONESWEAPONWHEEL_NUMPLACES];
            REQUIRE(JonesWeaponWheelWidget_DescribeForTest(canvasWidth, pixelScale,
                aSegments, JONESWEAPONWHEEL_NUMPLACES) == JONESWEAPONWHEEL_NUMPLACES);

            for ( int place = 0; place < JONESWEAPONWHEEL_NUMPLACES; ++place )
            {
                const JonesWeaponWheelSegmentForTest& segment = aSegments[place];
                CHECK(segment.place == place);
                CHECK(segment.centerAngleDegrees == static_cast<float>(place) * 30.0f);
                const float values[] = {
                    segment.rect.x * pixelScale,
                    segment.rect.y * pixelScale,
                    segment.rect.width * pixelScale,
                    segment.rect.height * pixelScale,
                    segment.iconRect.x * pixelScale,
                    segment.iconRect.y * pixelScale,
                    segment.iconRect.width * pixelScale,
                    segment.iconRect.height * pixelScale,
                };
                for ( float value : values )
                {
                    CHECK(std::fabs(value - std::round(value)) < 1.0e-3f);
                }
                if ( aspect == 1 )
                {
                    CHECK(segment.rect.x >= 0.0f);
                    CHECK(segment.rect.y >= 0.0f);
                    CHECK(segment.rect.x + segment.rect.width <= canvasWidth);
                    CHECK(segment.rect.y + segment.rect.height <= 480.0f);
                    CHECK(segment.iconRect.x >= 0.0f);
                    CHECK(segment.iconRect.y >= 0.0f);
                    CHECK(segment.iconRect.x + segment.iconRect.width <= canvasWidth);
                    CHECK(segment.iconRect.y + segment.iconRect.height <= 480.0f);
                }
            }

            // Place 0 sits at the top, place 3 to the right, place 6 at the bottom and place 9
            // left.
            const float centerX = canvasWidth * 0.5f;
            const babylon::ui::Rect& top = aSegments[0].rect;
            const babylon::ui::Rect& right = aSegments[3].rect;
            const babylon::ui::Rect& bottom = aSegments[6].rect;
            const babylon::ui::Rect& left = aSegments[9].rect;
            CHECK(std::fabs(top.x + top.width * 0.5f - centerX) <= 1.0f);
            CHECK(top.y + top.height < 233.0f);
            CHECK(right.x + right.width * 0.5f > centerX);
            CHECK(std::fabs(right.y + right.height * 0.5f - 233.0f) <= 1.0f);
            CHECK(bottom.y > 233.0f);
            CHECK(left.x + left.width < centerX);

            const babylon::ui::Rect disc =
                JonesWeaponWheelWidget_DiscRectForTest(canvasWidth, pixelScale);
            const float discValues[] = { disc.x * pixelScale, disc.y * pixelScale,
                disc.width * pixelScale, disc.height * pixelScale };
            for ( float value : discValues )
            {
                CHECK(std::fabs(value - std::round(value)) < 1.0e-3f);
            }
            if ( aspect == 1 )
            {
                CHECK(disc.x >= 0.0f);
                CHECK(disc.y >= 0.0f);
                CHECK(disc.x + disc.width <= canvasWidth);
                CHECK(disc.y + disc.height <= 480.0f);
            }
        }
    }
}

TEST_CASE("the widget knows which places draw icons, counts, names and disabled text")
{
    WheelTest test;
    test.ResetWorld();
    test.SetPlace(0, true, true, false, 5);
    test.SetPlace(1, true, false, false, 0);
    test.SetPlace(2, true, true, false, 3);
    test.SetPlace(3, true, false, true, JONESWEAPONWHEEL_COUNT_NONE);
    test.SetPlace(4, true, true, false, JONESWEAPONWHEEL_COUNT_NONE);
    test.SetPlace(5, false, false, false, JONESWEAPONWHEEL_COUNT_NONE);
    test.OpenWheel(2);

    JonesWeaponWheelSegmentForTest aSegments[JONESWEAPONWHEEL_NUMPLACES];
    REQUIRE(JonesWeaponWheelWidget_DescribeForTest(640.0f, 1.0f, aSegments,
        JONESWEAPONWHEEL_NUMPLACES) == JONESWEAPONWHEEL_NUMPLACES);

    CHECK(aSegments[0].bDrawIcon);
    CHECK(aSegments[0].iconAlpha == 1.0f);
    CHECK(aSegments[0].fillAlpha == doctest::Approx(0.55f));
    CHECK(aSegments[0].outlineAlpha == doctest::Approx(0.25f));
    CHECK_FALSE(aSegments[0].bShowName);
    CHECK_FALSE(aSegments[0].bShowCountLine);

    // Found but not usable dims the icon and the segment fill.
    CHECK(aSegments[1].bDrawIcon);
    CHECK(aSegments[1].iconAlpha == doctest::Approx(0.35f));
    CHECK(aSegments[1].fillAlpha == doctest::Approx(0.28f));
    CHECK(aSegments[1].outlineAlpha == doctest::Approx(0.25f));

    // The pointed usable place shows its name, count and a larger icon box.
    CHECK(aSegments[2].bPointed);
    CHECK(aSegments[2].bDrawIcon);
    CHECK(aSegments[2].fillAlpha == doctest::Approx(0.55f));
    CHECK(aSegments[2].outlineAlpha == doctest::Approx(0.9f));
    CHECK(aSegments[2].bShowName);
    CHECK(aSegments[2].bShowCountLine);
    CHECK_FALSE(aSegments[2].bUseNoUseText);
    CHECK(aSegments[2].count == 3);
    CHECK(aSegments[2].iconRect.width > aSegments[0].iconRect.width);

    // A disabled pointed place shows the game's own no-use text instead of a count.
    test.Snapshot().pointedPlace = 3;
    test.State().pointedPlace = 3;
    REQUIRE(JonesWeaponWheelWidget_DescribeForTest(640.0f, 1.0f, aSegments,
        JONESWEAPONWHEEL_NUMPLACES) == JONESWEAPONWHEEL_NUMPLACES);
    CHECK(aSegments[3].bPointed);
    CHECK(aSegments[3].bDisabled);
    CHECK(aSegments[3].fillAlpha == doctest::Approx(0.18f));
    CHECK(aSegments[3].outlineAlpha == doctest::Approx(0.45f));
    CHECK(aSegments[3].bShowName);
    CHECK(aSegments[3].bShowCountLine);
    CHECK(aSegments[3].bUseNoUseText);
    CHECK(aSegments[3].bDrawIcon);
    CHECK(aSegments[3].iconAlpha == doctest::Approx(0.35f));

    // A pointed usable place with no count shows only its name.
    test.Snapshot().pointedPlace = 4;
    test.State().pointedPlace = 4;
    REQUIRE(JonesWeaponWheelWidget_DescribeForTest(640.0f, 1.0f, aSegments,
        JONESWEAPONWHEEL_NUMPLACES) == JONESWEAPONWHEEL_NUMPLACES);
    CHECK(aSegments[4].bShowName);
    CHECK(aSegments[4].fillAlpha == doctest::Approx(0.55f));
    CHECK(aSegments[4].outlineAlpha == doctest::Approx(0.9f));
    CHECK_FALSE(aSegments[4].bShowCountLine);
    CHECK_FALSE(aSegments[4].bUseNoUseText);
    CHECK(aSegments[4].count == JONESWEAPONWHEEL_COUNT_NONE);

    // A never-found pointed place shows nothing and has no icon.
    test.Snapshot().pointedPlace = 5;
    test.State().pointedPlace = 5;
    REQUIRE(JonesWeaponWheelWidget_DescribeForTest(640.0f, 1.0f, aSegments,
        JONESWEAPONWHEEL_NUMPLACES) == JONESWEAPONWHEEL_NUMPLACES);
    CHECK_FALSE(aSegments[5].bDrawIcon);
    CHECK(aSegments[5].fillAlpha == doctest::Approx(0.18f));
    CHECK(aSegments[5].outlineAlpha == doctest::Approx(0.45f));
    CHECK_FALSE(aSegments[5].bShowName);
    CHECK_FALSE(aSegments[5].bShowCountLine);
    CHECK(aSegments[5].iconAlpha == 0.0f);

    // A pointed found-but-empty place also uses the cannot-pick highlight.
    test.Snapshot().pointedPlace = 1;
    test.State().pointedPlace = 1;
    REQUIRE(JonesWeaponWheelWidget_DescribeForTest(640.0f, 1.0f, aSegments,
        JONESWEAPONWHEEL_NUMPLACES) == JONESWEAPONWHEEL_NUMPLACES);
    CHECK(aSegments[1].bPointed);
    CHECK_FALSE(aSegments[1].bUsable);
    CHECK(aSegments[1].fillAlpha == doctest::Approx(0.18f));
    CHECK(aSegments[1].outlineAlpha == doctest::Approx(0.45f));
}

TEST_CASE("the segment images are the right size and stay below the memory limit at 2160 lines")
{
    WheelTest test;
    test.SetAllPlacesFoundUsable();
    test.OpenWheel(0);

    JonesHudWidgetFrame frame = test.MakeFrame(1.0f);
    test.PrepareAll(frame);
    JonesWeaponWheelSegmentForTest aSegments[JONESWEAPONWHEEL_NUMPLACES];
    REQUIRE(JonesWeaponWheelWidget_DescribeForTest(640.0f, 1.0f, aSegments,
        JONESWEAPONWHEEL_NUMPLACES) == JONESWEAPONWHEEL_NUMPLACES);
    for ( int place = 0; place < JONESWEAPONWHEEL_NUMPLACES; ++place )
    {
        CHECK(aSegments[place].imageWidth
            == static_cast<int>(std::lround(aSegments[place].rect.width)));
        CHECK(aSegments[place].imageHeight
            == static_cast<int>(std::lround(aSegments[place].rect.height)));
        CHECK(aSegments[place].bHasFillImage);
        CHECK(aSegments[place].bHasOutlineImage);
    }

    // At 2160 lines the 36 segment images (fill, outline and pointed outline for 12 places) stay
    // below 16 MB.
    JonesWeaponWheelWidget_ResetStatsForTest();
    JonesWeaponWheelWidget_Reset();
    JonesHudWidgetFrame highFrame = test.MakeFrame(4.5f, 3840.0f / 4.5f);
    test.PrepareAll(highFrame);
    const std::size_t bytes = JonesWeaponWheelWidget_SegmentImageBytesForTest();
    CHECK(bytes > 0u);
    CHECK(bytes < 16u * 1024u * 1024u);
    CHECK(JonesWeaponWheelWidget_ImagesMadeForTest() == 37u);
}

TEST_CASE("changing the size, device or icon generation releases the old images")
{
    WheelTest test;
    test.SetAllIcons(1u);
    test.SetAllPlacesFoundUsable();
    test.OpenWheel(0);

    JonesHudWidgetFrame frame = test.MakeFrame(1.0f);
    test.PrepareAll(frame);
    const std::size_t madeOnce = JonesWeaponWheelWidget_ImagesMadeForTest();
    CHECK(madeOnce == 61u); // 37 shapes and 24 icons
    CHECK(JonesWeaponWheelWidget_ImagesReleasedForTest() == 0u);

    JonesWeaponWheelWidget_Prepare(frame);
    CHECK(JonesWeaponWheelWidget_ImagesMadeForTest() == madeOnce);
    CHECK(JonesWeaponWheelWidget_ImagesReleasedForTest() == 0u);

    // A pixel-size change releases the old images and makes new ones.
    frame.pixelScale = 2.0f;
    JonesWeaponWheelWidget_Prepare(frame);
    CHECK(JonesWeaponWheelWidget_ImagesReleasedForTest() > 0u);
    CHECK(JonesWeaponWheelWidget_ImagesMadeForTest() > madeOnce);
    test.PrepareAll(frame);
    const std::size_t madeAfterSize = JonesWeaponWheelWidget_ImagesMadeForTest();
    const std::size_t releasedAfterSize = JonesWeaponWheelWidget_ImagesReleasedForTest();
    CHECK(madeAfterSize - releasedAfterSize == 61u);
    JonesWeaponWheelWidget_Prepare(frame);
    CHECK(JonesWeaponWheelWidget_ImagesMadeForTest() == madeAfterSize);
    CHECK(JonesWeaponWheelWidget_ImagesReleasedForTest() == releasedAfterSize);

    // A new icon generation releases the icons and makes them again.
    ++g_iconStub.generation;
    JonesWeaponWheelWidget_Prepare(frame);
    CHECK(JonesWeaponWheelWidget_ImagesReleasedForTest() > releasedAfterSize);
    CHECK(JonesWeaponWheelWidget_ImagesMadeForTest() > madeAfterSize);
    test.PrepareAll(frame);
    const std::size_t madeAfterGeneration = JonesWeaponWheelWidget_ImagesMadeForTest();
    const std::size_t releasedAfterGeneration =
        JonesWeaponWheelWidget_ImagesReleasedForTest();
    CHECK(madeAfterGeneration - releasedAfterGeneration == 61u);

    // pfReset only forgets the ids; the host destroys the old painter's textures.
    JonesWeaponWheelWidget_Reset();
    CHECK(JonesWeaponWheelWidget_ImagesReleasedForTest() == releasedAfterGeneration);

    render::NullDevice secondDevice;
    uirender::RenderPainter secondPainter(secondDevice);
    JonesHudWidgetFrame secondFrame{
        secondPainter, test.testContext.context, 0, 640.0f, 480.0f, 2.0f, nullptr, nullptr };
    test.PrepareAll(secondFrame);
    CHECK(JonesWeaponWheelWidget_ImagesReleasedForTest() == releasedAfterGeneration);
    CHECK(JonesWeaponWheelWidget_ImagesMadeForTest() == madeAfterGeneration + 61u);
}

TEST_CASE("images are made ahead in small steps while the wheel is active")
{
    WheelTest test;
    test.SetAllIcons(1u);
    g_iconStub.requests = 0;

    JonesWeaponWheelGame_SetActiveForTest(true, false);
    CHECK_FALSE(JonesWeaponWheelWidget_WantsPrepare());
    CHECK(g_iconStub.requests == 0u);

    JonesWeaponWheelGame_SetActiveForTest(true, true);
    CHECK(JonesWeaponWheelWidget_WantsPrepare());
    CHECK(g_iconStub.requests > 0u);

    JonesHudWidgetFrame frame = test.MakeFrame(1.0f);
    std::size_t previous = JonesWeaponWheelWidget_ImagesMadeForTest();
    for ( int step = 0; step < 80; ++step )
    {
        JonesWeaponWheelWidget_Prepare(frame);
        const std::size_t made = JonesWeaponWheelWidget_ImagesMadeForTest();
        const std::size_t added = made - previous;
        CHECK(added <= 2u);
        previous = made;
    }
    CHECK(JonesWeaponWheelWidget_ImagesMadeForTest() == 61u);
    CHECK(JonesWeaponWheelWidget_ImagesReleasedForTest() == 0u);
}

TEST_CASE("the wheel fades in and out on real time and a reset hides it at once")
{
    WheelTest test;
    test.SetAllPlacesFoundUsable();
    test.OpenWheel(2);

    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == 0.0f);
    CHECK(JonesWeaponWheelWidget_GetScaleForTest() == doctest::Approx(0.94f));
    CHECK_FALSE(JonesWeaponWheelWidget_WantsDraw());

    test.AdvanceMs(60);
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == doctest::Approx(0.5f));
    CHECK(JonesWeaponWheelWidget_GetScaleForTest() == doctest::Approx(0.97f));
    CHECK(JonesWeaponWheelWidget_WantsDraw());

    test.AdvanceMs(60);
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == 1.0f);
    CHECK(JonesWeaponWheelWidget_GetScaleForTest() == 1.0f);
    CHECK(JonesWeaponWheelWidget_WantsDraw());

    // Closing keeps the last snapshot and fades out over 100 ms.
    test.State().bOpen = false;
    test.State().pointedPlace = -1;
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == 1.0f);
    CHECK(JonesWeaponWheelWidget_WantsDraw());

    test.AdvanceMs(50);
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == doctest::Approx(0.5f));
    CHECK(JonesWeaponWheelWidget_WantsDraw());

    test.AdvanceMs(50);
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == 0.0f);
    CHECK_FALSE(JonesWeaponWheelWidget_WantsDraw());

    // A game reset clears the snapshot and hides it at once.
    test.AdvanceMs(50);
    test.OpenWheel(2);
    test.AdvanceMs(120);
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == 1.0f);
    JonesWeaponWheelGame_Reset();
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == 0.0f);
    CHECK_FALSE(JonesWeaponWheelWidget_WantsDraw());
}

TEST_CASE("nothing is wanted or drawn while the wheel is off or closed")
{
    WheelTest test;
    JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_NONE,
        JONESCONTROL_ACTION_ACTIVATE);

    // Off: no prepare request and no host frame.
    JonesWeaponWheelGame_SetActiveForTest(true, false);
    g_iconStub.requests = 0;
    CHECK_FALSE(JonesWeaponWheelWidget_WantsDraw());
    CHECK_FALSE(JonesWeaponWheelWidget_WantsPrepare());
    CHECK(g_iconStub.requests == 0u);
    render::CommandList offList = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(JonesHudOverlay_WidgetsForTest(), offList,
        MakeTarget()));
    CHECK(offList.commands().empty());
    CHECK(JonesWeaponWheelWidget_ImagesMadeForTest() == 0u);

    // Active and closed: the host may prepare ahead, but draws nothing.
    test.SetAllIcons(1u);
    JonesWeaponWheelGame_SetActiveForTest(true, true);
    CHECK_FALSE(JonesWeaponWheelWidget_WantsDraw());
    CHECK(JonesWeaponWheelWidget_WantsPrepare());
    render::CommandList closedList = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(JonesHudOverlay_WidgetsForTest(), closedList,
        MakeTarget()));
    CHECK(closedList.commands().empty());
    const std::size_t madeWhileClosed = JonesWeaponWheelWidget_ImagesMadeForTest();
    CHECK(madeWhileClosed > 0u);
    CHECK(madeWhileClosed <= 2u);

    // Open, then fully closed: wanted and drawn while fading, then neither.
    test.SetAllPlacesFoundUsable();
    test.OpenWheel(2);
    test.AdvanceMs(120);
    CHECK(JonesWeaponWheelWidget_WantsDraw());
    test.State().bOpen = false;
    test.State().pointedPlace = -1;
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == 1.0f);
    test.AdvanceMs(100);
    CHECK_FALSE(JonesWeaponWheelWidget_WantsDraw());
    render::CommandList fadedList = test.device.beginFrame();
    CHECK_FALSE(JonesHudOverlay_DrawForTest(JonesHudOverlay_WidgetsForTest(), fadedList,
        MakeTarget()));
    CHECK(fadedList.commands().empty());
}

TEST_CASE("the name breaks at a space or shrinks to fit")
{
    babylon::ui::NullPainterDesc desc;
    desc.glyphWidth = 10.0f;
    desc.lineHeight = 19.0f;
    babylon::ui::NullPainter painter(desc);

    const JonesWeaponWheelTextLayoutForTest shortName =
        JonesWeaponWheelWidget_LayoutNameForTest(painter, 1u, "Whip");
    CHECK(shortName.numLines == 1);
    CHECK_FALSE(shortName.bShrunk);
    CHECK(shortName.pixelHeight == 28.0f);
    CHECK(shortName.aLines[0] == "Whip");

    const JonesWeaponWheelTextLayoutForTest wrapped =
        JonesWeaponWheelWidget_LayoutNameForTest(painter, 1u, "Super duper longname");
    CHECK(wrapped.numLines == 2);
    CHECK_FALSE(wrapped.bShrunk);
    CHECK(wrapped.pixelHeight == 28.0f);
    CHECK(wrapped.aLines[0] == "Super duper");
    CHECK(wrapped.aLines[1] == "longname");

    const JonesWeaponWheelTextLayoutForTest shrunk =
        JonesWeaponWheelWidget_LayoutNameForTest(painter, 1u, "Maschinenpistole");
    CHECK(shrunk.numLines == 1);
    CHECK(shrunk.bShrunk);
    CHECK(shrunk.pixelHeight < 28.0f);
    CHECK(shrunk.pixelHeight > 0.0f);
    CHECK(shrunk.aLines[0] == "Maschinenpistole");

    // Two name lines plus a count line fit inside the centre disc.
    FixedFontPainter fixedPainter;
    const JonesWeaponWheelTextLayoutForTest twoLines =
        JonesWeaponWheelWidget_LayoutNameForTest(fixedPainter, 1u, "Super duper longname");
    REQUIRE(twoLines.numLines == 2);
    const float blockHeight = JonesWeaponWheelWidget_TextBlockHeightForTest(
        fixedPainter, 1u, 2u, "Super duper longname", true);
    CHECK(blockHeight == doctest::Approx(28.0f + 2.0f + 28.0f + 2.0f + 21.0f));
    CHECK(blockHeight <= 2.0f * JonesWeaponWheelLayout::kDiscRadius);
}

TEST_CASE("Prepare loads every font and Draw loads none")
{
    WheelTest test;
    test.ResetWorld();
    test.SetAllPlacesFoundUsable();
    test.OpenWheel(3);

    LoadFontCounter counter;
    counter.font = JonesUiAssets_LoadFont(*test.painter, *test.testContext.pFileSystem,
        "fonts/Jost[wght].ttf", 14.0f);
    REQUIRE(counter.font != 0);
    JonesUiTest_SetString("JONES_STR_INV_MAUSER", "SupercalifragilisticexpialidociousSupercalifragilisticexpialidociousSupercalifragilisticexpialidocious");

    JonesHudWidgetFrame frame = test.MakeFrame(1.0f);
    frame.font = counter.font;
    frame.pfLoadFont = &CountingLoadFont;
    frame.pFontUser = &counter;

    JonesWeaponWheelWidget_Prepare(frame);
    CHECK(counter.calls == 3); // the two fixed sizes and the shrunk name
    const int callsAfterFirst = counter.calls;

    test.AdvanceMs(120);
    JonesWeaponWheelWidget_Draw(frame);
    CHECK(counter.calls == callsAfterFirst);

    // The shrunk name is loaded by the same layout on the next prepared frame.
    JonesWeaponWheelWidget_Prepare(frame);
    CHECK(counter.calls == callsAfterFirst + 1);
    const int callsAfterSecond = counter.calls;
    JonesWeaponWheelWidget_Draw(frame);
    CHECK(counter.calls == callsAfterSecond);

    JonesUiTest_SetString(nullptr, nullptr);
}

TEST_CASE("a closed wheel leaves the HUD host's draw unchanged")
{
    WheelTest test;
    JonesWeaponWheelGame_SetActiveForTest(true, false);
    JonesHudPrompt_SetInteraction(JONESHUD_INTERACTIONPROMPT_USE,
        JONESCONTROL_ACTION_ACTIVATE);

    const std::span<const JonesHudWidget> widgets = JonesHudOverlay_WidgetsForTest();
    REQUIRE(widgets.size() >= 3u);
    const std::span<const JonesHudWidget> withoutWheel(widgets.data(), widgets.size() - 1u);

    render::CommandList expected = test.device.beginFrame();
    REQUIRE(JonesHudOverlay_DrawForTest(withoutWheel, expected, MakeTarget()));

    render::CommandList actual = test.device.beginFrame();
    REQUIRE(JonesHudOverlay_DrawForTest(widgets, actual, MakeTarget()));
    CHECK(actual.commands() == expected.commands());
}
