// Added: the healing page's drawing geometry, place states, set-item icon, centre text, image
// cache lifecycle and page retention while fading. The tests drive the real widget and shared
// canvas with a Null render device and the local item icon stub.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesHealthPageWidget.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelWidget.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <Jones3D/Display/JonesHudIcons.h>

#include <sith/Gameplay/sithHealthChoice.h>

#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/stdControl.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>
#include <babylon/render/NullDevice.h>
#include <babylon/ui/NullPainter.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>

extern "C" void JonesUiTest_SetString(const char* pKey, const char* pValue);

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

    constexpr float kDegreesToRadians = 3.14159265358979323846f / 180.0f;
    constexpr float kStepDegrees = 360.0f / 5.0f;

    struct IconLoad
    {
        int calls = 0;
    };

    ui::ImageId LoadTestIcon(void* pUser, const char* pPath)
    {
        (void)pPath;
        IconLoad* pLoad = static_cast<IconLoad*>(pUser);
        ++pLoad->calls;
        return static_cast<ui::ImageId>(200 + pLoad->calls);
    }

    class FixedFontPainter final : public ui::Painter
    {
    public:
        explicit FixedFontPainter(float lineHeight = 21.0f) : m_lineHeight(lineHeight) {}
        ui::Size measureText(ui::FontId, std::string_view text) const override
        {
            return ui::Size{ static_cast<float>(text.size()) * 10.0f, m_lineHeight };
        }
        void fillRect(const ui::Rect&, const ui::Color&) override {}
        void drawImage(ui::ImageId, const ui::Rect&) override {}
        void drawText(ui::FontId, std::string_view, const ui::Rect&, ui::TextAlign,
            const ui::Color&) override {}
        void pushClip(const ui::Rect&) override {}
        void popClip() override {}

    private:
        float m_lineHeight;
    };

    struct PageTest
    {
        SettingsTestContext testContext;
        render::NullDevice device;
        std::unique_ptr<uirender::RenderPainter> painter;
        JonesControlsScheme scheme{};
        std::uint32_t nextGamepad = 1u;

        PageTest()
        {
            testContext.context.pRenderDevice = &device;
            painter = std::make_unique<uirender::RenderPainter>(device);
            stdBabylonEvents_Reset();
            ResetIconStub();
            JonesUiText_SetLanguage(JonesUiLanguage::English);
            JonesWeaponWheelGame_Reset();
            JonesWeaponWheelGame_SetActiveForTest(true, true);
            JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
            JonesWeaponWheelWidget_Reset();
            JonesWeaponWheelWidget_ResetStatsForTest();
            JonesHealthPageWidget_ResetStatsForTest();
            static_cast<void>(testContext.clock.advance(std::chrono::milliseconds(1000)));
            static_cast<void>(JonesWeaponWheelWidget_WantsDraw());
        }

        ~PageTest()
        {
            JonesWeaponWheelHealthHint_SetSchemeForTest(nullptr);
            JonesWeaponWheelHealthHint_Reset();
            JonesWeaponWheelWidget_Reset();
            JonesWeaponWheelGame_SetOpenedByPadForTest(false, false);
            JonesWeaponWheelGame_SetActiveForTest(false, false);
            JonesWeaponWheelGame_Reset();
            JonesUiTest_SetString(nullptr, nullptr);
            JonesUiText_SetLanguage(JonesUiLanguage::English);
            stdBabylonEvents_Reset();
            painter.reset();
        }

        void AdvanceMs(int msec)
        {
            static_cast<void>(testContext.clock.advance(std::chrono::milliseconds(msec)));
        }

        JonesWeaponWheelState& WheelState()
        {
            return *const_cast<JonesWeaponWheelState*>(JonesWeaponWheelGame_GetState());
        }

        JonesWeaponWheelSnapshot& WheelSnapshot()
        {
            return *const_cast<JonesWeaponWheelSnapshot*>(
                JonesWeaponWheelGame_GetSnapshot());
        }

        JonesHealthChoiceSnapshot& HealthSnapshot()
        {
            return *const_cast<JonesHealthChoiceSnapshot*>(
                JonesHealthChoiceGame_GetSnapshot());
        }

        void OpenHealingPage(void)
        {
            JonesHealthChoiceSnapshot& snapshot = HealthSnapshot();
            snapshot = JonesHealthChoiceSnapshot{};
            snapshot.bValid = true;
            snapshot.bPageShown = true;
            snapshot.pointedPlace = -1;
            for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
            {
                snapshot.aPlaces[place].itemId = sithHealthChoice_aItems[place];
                snapshot.aPlaces[place].count = 1;
                snapshot.aPlaces[place].bCarried = true;
                snapshot.aPlaces[place].bUsable = true;
            }
        }

        void SetPlace(int place, int count, bool bCarried, bool bUsable)
        {
            JonesHealthChoiceSnapshot& snapshot = HealthSnapshot();
            snapshot.aPlaces[place].itemId = sithHealthChoice_aItems[place];
            snapshot.aPlaces[place].count = count;
            snapshot.aPlaces[place].bCarried = bCarried;
            snapshot.aPlaces[place].bUsable = bUsable;
        }

        void SetAllIcons(std::uint32_t generation = 1u)
        {
            ResetIconStub();
            for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
            {
                g_iconStub.ids.insert(sithHealthChoice_aItems[place]);
            }
            g_iconStub.ids.insert(1);
            g_iconStub.ids.insert(2);
            g_iconStub.ids.insert(3);
            g_iconStub.ids.insert(4);
            g_iconStub.ids.insert(5);
            g_iconStub.ids.insert(6);
            g_iconStub.ids.insert(7);
            g_iconStub.ids.insert(8);
            g_iconStub.ids.insert(9);
            g_iconStub.ids.insert(10);
            g_iconStub.ids.insert(11);
            g_iconStub.ids.insert(12);
            g_iconStub.ids.insert(13);
            g_iconStub.generation = generation;
        }

        JonesHudWidgetFrame MakeFrame(float pixelScale = 1.0f, float canvasWidth = 640.0f,
            void* pIconUser = nullptr)
        {
            return JonesHudWidgetFrame{
                *painter,
                testContext.context,
                0,
                canvasWidth,
                480.0f,
                pixelScale,
                &LoadTestIcon,
                pIconUser,
                nullptr,
                nullptr,
            };
        }

        void PrepareAllHealth(JonesHudWidgetFrame& frame, int maxSteps = 80)
        {
            std::size_t previous = JonesHealthPageWidget_ImagesMadeForTest();
            for ( int step = 0; step < maxSteps; ++step )
            {
                JonesHealthPageWidget_Prepare(frame, 2);
                const std::size_t made = JonesHealthPageWidget_ImagesMadeForTest();
                if ( made == previous )
                {
                    break;
                }
                previous = made;
            }
        }

        void BindHealthIcon(void)
        {
            std::memset(&scheme, 0, sizeof(scheme));
            REQUIRE(JonesControlSchemes_AddBinding(&scheme, JONESCONTROL_ACTION_HEALTH,
                STDCONTROL_JOYSTICK_GETBUTTON(0, 0)) == 1);
            JonesWeaponWheelHealthHint_SetSchemeForTest(&scheme);
            input::InputState& input = stdBabylonEvents_InputState();
            const platform::GamepadId id = nextGamepad++;
            input.apply(platform::GamepadConnected{ id, platform::GamepadType::Xbox });
            input.apply(platform::GamepadButtonChanged{
                id, platform::GamepadButton::South, true });
            input.apply(platform::GamepadButtonChanged{
                id, platform::GamepadButton::South, false });
        }
    };
}

TEST_CASE("the healing page has five whole-pixel segments inside the ring")
{
    PageTest test;
    test.OpenHealingPage();

    const struct
    {
        float width;
        float height;
    } aResolutions[] = {
        { 640.0f, 480.0f },
        { 1920.0f, 1080.0f },
        { 2560.0f, 1440.0f },
        { 3440.0f, 1440.0f },
    };

    for ( size_t r = 0; r < STD_ARRAYLEN(aResolutions); ++r )
    {
        const float pixelScale = aResolutions[r].height / 480.0f;
        const float canvasWidth = 480.0f * aResolutions[r].width / aResolutions[r].height;
        const float centerX = canvasWidth * 0.5f;
        JonesHealthPageSegmentForTest aSegments[JONESHEALTHPAGE_NUMPLACES];
        REQUIRE(JonesHealthPageWidget_DescribeForTest(canvasWidth, pixelScale,
            aSegments, JONESHEALTHPAGE_NUMPLACES) == JONESHEALTHPAGE_NUMPLACES);

        for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
        {
            const JonesHealthPageSegmentForTest& segment = aSegments[place];
            CHECK(segment.place == place);
            CHECK(segment.itemId == sithHealthChoice_aItems[place]);
            CHECK(segment.centerAngleDegrees == doctest::Approx(place * 72.0f));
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
            CHECK(segment.rect.x >= 0.0f);
            CHECK(segment.rect.y >= 0.0f);
            CHECK(segment.rect.x + segment.rect.width <= canvasWidth);
            CHECK(segment.rect.y + segment.rect.height <= 480.0f);
            CHECK(segment.iconRect.x >= 0.0f);
            CHECK(segment.iconRect.y >= 0.0f);
            CHECK(segment.iconRect.x + segment.iconRect.width <= canvasWidth);
            CHECK(segment.iconRect.y + segment.iconRect.height <= 480.0f);

            const float tolerance = 1.0f / pixelScale;
            CHECK(segment.rect.x >= centerX
                - JonesWeaponWheelLayout::kOuterRadius - tolerance);
            CHECK(segment.rect.x + segment.rect.width <= centerX
                + JonesWeaponWheelLayout::kOuterRadius + tolerance);
            CHECK(segment.rect.y >= JonesWeaponWheelLayout::kCenterY
                - JonesWeaponWheelLayout::kOuterRadius - tolerance);
            CHECK(segment.rect.y + segment.rect.height <= JonesWeaponWheelLayout::kCenterY
                + JonesWeaponWheelLayout::kOuterRadius + tolerance);
            const ui::Point centerPoint{ centerX, JonesWeaponWheelLayout::kCenterY };
            CHECK_FALSE(segment.rect.contains(centerPoint));
        }
    }

    // The geometric wedges do not overlap: each has half its step minus the 1.6 degree gap.
    const float half = JonesWeaponWheelLayout::HalfAngleDegrees(kStepDegrees);
    CHECK(half < kStepDegrees * 0.5f);
    const float aRadii[] = {
        JonesWeaponWheelLayout::kInnerRadius + 1.0f,
        (JonesWeaponWheelLayout::kInnerRadius + JonesWeaponWheelLayout::kOuterRadius) * 0.5f,
        JonesWeaponWheelLayout::kOuterRadius - 1.0f,
    };
    for ( float radius : aRadii )
    {
        for ( float angle = 0.0f; angle < 360.0f; angle += 0.25f )
        {
            int inside = 0;
            for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
            {
                float diff = angle - static_cast<float>(place) * kStepDegrees;
                while ( diff > 180.0f )
                {
                    diff -= 360.0f;
                }
                while ( diff < -180.0f )
                {
                    diff += 360.0f;
                }
                if ( std::fabs(diff) < half )
                {
                    ++inside;
                }
            }
            CHECK(inside <= 1);
        }
    }
}

TEST_CASE("the healing places show icons, counts, dimming and centre text")
{
    PageTest test;
    test.OpenHealingPage();
    JonesHealthChoiceSnapshot& snapshot = test.HealthSnapshot();
    test.SetPlace(0, 3, true, true);
    test.SetPlace(1, 2, true, false);   // temporarily disabled
    test.SetPlace(2, 0, false, false);  // none left
    test.SetPlace(3, 1, true, true);
    test.SetPlace(4, 1, true, false);   // poison kit while not poisoned
    snapshot.bPoisoned = false;
    snapshot.pointedPlace = 0;
    snapshot.bHasPointed = true;
    JonesHealthPageSegmentForTest aSegments[JONESHEALTHPAGE_NUMPLACES];
    REQUIRE(JonesHealthPageWidget_DescribeForTest(640.0f, 1.0f, aSegments,
        JONESHEALTHPAGE_NUMPLACES) == JONESHEALTHPAGE_NUMPLACES);

    // Carried and usable: full icon, usable place highlight.
    CHECK(aSegments[0].bPointed);
    CHECK(aSegments[0].bCarried);
    CHECK(aSegments[0].bUsable);
    CHECK(aSegments[0].bDrawIcon);
    CHECK(aSegments[0].iconAlpha == doctest::Approx(1.0f));
    CHECK(aSegments[0].count == 3);
    CHECK(aSegments[0].fillAlpha == doctest::Approx(0.55f));
    CHECK(aSegments[0].outlineAlpha == doctest::Approx(0.9f));
    CHECK(aSegments[0].countRect.y > aSegments[0].iconRect.y);

    // Disabled and empty places dim the icon and the unpointed fill.
    CHECK_FALSE(aSegments[1].bUsable);
    CHECK(aSegments[1].bDrawIcon);
    CHECK(aSegments[1].iconAlpha == doctest::Approx(0.35f));
    CHECK(aSegments[1].count == 2);
    CHECK(aSegments[1].fillAlpha == doctest::Approx(0.28f));
    CHECK(aSegments[1].outlineAlpha == doctest::Approx(0.25f));
    CHECK(aSegments[2].bDrawIcon);
    CHECK(aSegments[2].iconAlpha == doctest::Approx(0.35f));
    CHECK(aSegments[2].count == 0);

    // 46 is unusable while Indy is not poisoned.
    CHECK_FALSE(aSegments[4].bUsable);
    CHECK(aSegments[4].iconAlpha == doctest::Approx(0.35f));

    FixedFontPainter painter;

    JonesHealthPageCentreForTest centre =
        JonesHealthPageWidget_CentreForTest(painter, 1u, 640.0f, 1.0f);
    CHECK(centre.bShown);
    CHECK(centre.name == "Small herbs");
    CHECK(centre.countText == "3");
    CHECK(centre.numLines == 1);

    snapshot.pointedPlace = 1;
    snapshot.bHasPointed = true;
    JonesUiTest_SetString("JONES_STR_INV_NOUSE", "Cannot use");
    centre = JonesHealthPageWidget_CentreForTest(painter, 1u, 640.0f, 1.0f);
    CHECK(centre.name == "Small health pack");
    CHECK(centre.countText == "Cannot use");

    snapshot.pointedPlace = 2;
    centre = JonesHealthPageWidget_CentreForTest(painter, 1u, 640.0f, 1.0f);
    CHECK(centre.name == "Big herbs");
    CHECK(centre.countText == "0");

    snapshot.pointedPlace = 4;
    centre = JonesHealthPageWidget_CentreForTest(painter, 1u, 640.0f, 1.0f);
    CHECK(centre.name == "Poison kit");
    CHECK(centre.countText == "Not poisoned");
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    centre = JonesHealthPageWidget_CentreForTest(painter, 1u, 640.0f, 1.0f);
    CHECK(centre.countText == "Nicht vergiftet");

    JonesUiText_SetLanguage(JonesUiLanguage::English);
    snapshot.bPoisoned = true;
    snapshot.aPlaces[4].bUsable = true;
    centre = JonesHealthPageWidget_CentreForTest(painter, 1u, 640.0f, 1.0f);
    CHECK(centre.countText == "1");
    REQUIRE(JonesHealthPageWidget_DescribeForTest(640.0f, 1.0f, aSegments,
        JONESHEALTHPAGE_NUMPLACES) == JONESHEALTHPAGE_NUMPLACES);
    CHECK(aSegments[4].bUsable);
    CHECK(aSegments[4].iconAlpha == doctest::Approx(1.0f));

    // A poisoned but temporarily disabled kit uses the game's no-use text.
    snapshot.aPlaces[4].bUsable = false;
    centre = JonesHealthPageWidget_CentreForTest(painter, 1u, 640.0f, 1.0f);
    CHECK(centre.countText == "Cannot use");

    // The game's string table wins, and long names use the same wrap/shrink rules.
    JonesUiTest_SetString("JONES_STR_INV_MEDICINE", "M\xF6" "chten");
    test.SetPlace(1, 1, true, true);
    snapshot.pointedPlace = 1;
    centre = JonesHealthPageWidget_CentreForTest(painter, 1u, 640.0f, 1.0f);
    CHECK(centre.name == "M\xC3\xB6" "chten");

    FixedFontPainter fixedPainter;
    JonesUiTest_SetString("JONES_STR_INV_HERBSML", "Super duper longname");
    snapshot.pointedPlace = 0;
    centre = JonesHealthPageWidget_CentreForTest(fixedPainter, 1u, 640.0f, 1.0f);
    CHECK(centre.numLines == 2);
    CHECK(centre.aLines[0] == "Super duper");
    CHECK(centre.aLines[1] == "longname");
    JonesUiTest_SetString("JONES_STR_INV_HERBSML", "Maschinenpistolelang");
    centre = JonesHealthPageWidget_CentreForTest(fixedPainter, 1u, 640.0f, 1.0f);
    CHECK(centre.numLines == 1);
    CHECK(centre.bShrunk);
    CHECK(centre.pixelHeight < 28.0f);
}

TEST_CASE("the healing page images are made ahead and Draw makes none")
{
    PageTest test;
    test.OpenHealingPage();
    test.SetAllIcons(1u);
    JonesHudWidgetFrame frame = test.MakeFrame(1.0f);

    std::size_t previous = JonesHealthPageWidget_ImagesMadeForTest();
    for ( int step = 0; step < 80; ++step )
    {
        JonesHealthPageWidget_Prepare(frame, 2);
        const std::size_t made = JonesHealthPageWidget_ImagesMadeForTest();
        CHECK(made - previous <= 2u);
        previous = made;
    }
    CHECK(JonesHealthPageWidget_ImagesMadeForTest() == 26u); // 16 shapes and 10 icons
    CHECK(JonesHealthPageWidget_ImagesReleasedForTest() == 0u);

    const std::size_t madeBefore = JonesHealthPageWidget_ImagesMadeForTest();
    const std::size_t releasedBefore = JonesHealthPageWidget_ImagesReleasedForTest();
    test.WheelState() = JonesWeaponWheelState{};
    test.WheelState().bOpen = true;
    test.WheelState().pointedPlace = 0;
    test.WheelState().bHasPointed = true;
    test.WheelSnapshot() = JonesWeaponWheelSnapshot{};
    test.WheelSnapshot().bValid = true;
    test.WheelSnapshot().pointedPlace = 0;
    test.WheelSnapshot().aPlaces[0].bFound = true;
    test.WheelSnapshot().aPlaces[0].bUsable = true;
    static_cast<void>(JonesWeaponWheelWidget_WantsDraw());
    test.AdvanceMs(120);
    CHECK(JonesWeaponWheelWidget_WantsDraw());
    JonesWeaponWheelWidget_Draw(frame);
    JonesHealthPageWidget_Draw(frame, JonesWeaponWheelLayout::MakeGeometry(640.0f, 1.0f),
        1.0f, 1.0f);
    JonesHealthPageWidget_DrawCentre(frame, JonesWeaponWheelLayout::MakeGeometry(640.0f, 1.0f),
        1.0f);
    CHECK(JonesHealthPageWidget_ImagesMadeForTest() == madeBefore);
    CHECK(JonesHealthPageWidget_ImagesReleasedForTest() == releasedBefore);
}

TEST_CASE("the healing page prepares after the weapon page while active")
{
    PageTest test;
    test.OpenHealingPage();
    test.SetAllIcons(1u);
    test.WheelState().bOpen = true;
    test.WheelState().pointedPlace = 0;
    test.WheelSnapshot().bValid = true;
    test.WheelSnapshot().pointedPlace = 0;
    test.WheelSnapshot().aPlaces[0].bFound = true;
    test.WheelSnapshot().aPlaces[0].bUsable = true;
    JonesHudWidgetFrame frame = test.MakeFrame(1.0f);

    for ( int step = 0; step < 80; ++step )
    {
        JonesWeaponWheelWidget_Prepare(frame);
        if ( JonesHealthPageWidget_ImagesMadeForTest() > 0u )
        {
            CHECK(JonesWeaponWheelWidget_ImagesMadeForTest() >= 61u);
        }
    }
    CHECK(JonesWeaponWheelWidget_ImagesMadeForTest() == 61u);
    CHECK(JonesHealthPageWidget_ImagesMadeForTest() == 26u);
}

TEST_CASE("changing the scale or icon generation releases the healing images")
{
    PageTest test;
    test.OpenHealingPage();
    test.SetAllIcons(1u);
    JonesHudWidgetFrame frame = test.MakeFrame(1.0f);
    test.PrepareAllHealth(frame);
    const std::size_t madeOnce = JonesHealthPageWidget_ImagesMadeForTest();
    REQUIRE(madeOnce == 26u);
    CHECK(JonesHealthPageWidget_ImagesReleasedForTest() == 0u);

    JonesHealthPageWidget_Prepare(frame, 0);
    CHECK(JonesHealthPageWidget_ImagesMadeForTest() == madeOnce);
    CHECK(JonesHealthPageWidget_ImagesReleasedForTest() == 0u);

    // A scale change releases every old image; with no new budget made equals released.
    frame.pixelScale = 2.0f;
    JonesHealthPageWidget_Prepare(frame, 0);
    CHECK(JonesHealthPageWidget_ImagesReleasedForTest() == madeOnce);
    CHECK(JonesHealthPageWidget_ImagesMadeForTest()
        == JonesHealthPageWidget_ImagesReleasedForTest());

    test.PrepareAllHealth(frame);
    const std::size_t madeAfterScale = JonesHealthPageWidget_ImagesMadeForTest();
    const std::size_t releasedAfterScale = JonesHealthPageWidget_ImagesReleasedForTest();
    CHECK(madeAfterScale - releasedAfterScale == 26u);

    // A new icon generation releases only the icons and makes them again.
    ++g_iconStub.generation;
    JonesHealthPageWidget_Prepare(frame, 0);
    CHECK(JonesHealthPageWidget_ImagesReleasedForTest() > releasedAfterScale);
    test.PrepareAllHealth(frame);
    const std::size_t madeAfterGeneration = JonesHealthPageWidget_ImagesMadeForTest();
    const std::size_t releasedAfterGeneration =
        JonesHealthPageWidget_ImagesReleasedForTest();
    CHECK(madeAfterGeneration - releasedAfterGeneration == 26u);

    // Painter loss only forgets the ids; the next painter makes a fresh set.
    JonesHealthPageWidget_Reset();
    CHECK(JonesHealthPageWidget_ImagesReleasedForTest() == releasedAfterGeneration);
    render::NullDevice secondDevice;
    uirender::RenderPainter secondPainter(secondDevice);
    JonesHudWidgetFrame secondFrame{
        secondPainter, test.testContext.context, 0, 640.0f, 480.0f, 2.0f, nullptr, nullptr };
    test.PrepareAllHealth(secondFrame);
    CHECK(JonesHealthPageWidget_ImagesReleasedForTest() == releasedAfterGeneration);
    CHECK(JonesHealthPageWidget_ImagesMadeForTest() == madeAfterGeneration + 26u);
}

TEST_CASE("the page stays through the closing fade and a new opening starts on weapons")
{
    PageTest test;
    test.SetAllIcons(1u);
    test.OpenHealingPage();
    test.WheelState() = JonesWeaponWheelState{};
    test.WheelState().bOpen = true;
    test.WheelState().pointedPlace = 1;
    test.WheelState().bHasPointed = true;
    test.WheelSnapshot() = JonesWeaponWheelSnapshot{};
    test.WheelSnapshot().bValid = true;
    test.WheelSnapshot().pointedPlace = 1;
    test.WheelSnapshot().aPlaces[1].bFound = true;
    test.WheelSnapshot().aPlaces[1].bUsable = true;

    CHECK(JonesHealthPageWidget_IsShown());
    static_cast<void>(JonesWeaponWheelWidget_WantsDraw());
    test.AdvanceMs(120);
    CHECK(JonesWeaponWheelWidget_WantsDraw());
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == 1.0f);

    // Closing the wheel keeps the snapshot's page, so the fade still draws healing.
    test.WheelState().bOpen = false;
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == 1.0f);
    test.AdvanceMs(50);
    CHECK(JonesHealthPageWidget_IsShown());
    CHECK(JonesWeaponWheelWidget_WantsDraw());
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == doctest::Approx(0.5f));
    JonesHudWidgetFrame frame = test.MakeFrame(1.0f);
    JonesWeaponWheelWidget_Draw(frame);
    CHECK(JonesHealthPageWidget_IsShown());

    test.AdvanceMs(50);
    CHECK(JonesWeaponWheelWidget_GetOpacityForTest() == 0.0f);
    CHECK_FALSE(JonesWeaponWheelWidget_WantsDraw());

    // A new opening refreshes the snapshot to the weapon page.
    test.HealthSnapshot().bPageShown = false;
    test.WheelState().bOpen = true;
    CHECK_FALSE(JonesHealthPageWidget_IsShown());
}
