// Added: the healing page's set-item badge placement and count colour. They drive the real
// widget test surface with a fixed painter whose measured count line is used for the badge, and
// check every place and size, marked or unmarked, including the old radius-97 failure.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesHealthPageWidget.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelCanvas.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelWidget.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <sith/Gameplay/sithHealthChoice.h>

#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/stdControl.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>
#include <babylon/render/NullDevice.h>
#include <babylon/ui/Painter.h>
#include <babylon/uirender/RenderPainter.h>

#include <cmath>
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
    constexpr float kCountLineHeight = 14.0f;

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
        ui::Size measureText(ui::FontId, std::string_view text) const override
        {
            return ui::Size{ static_cast<float>(text.size()) * 10.0f, kCountLineHeight };
        }
        void fillRect(const ui::Rect&, const ui::Color&) override {}
        void drawImage(ui::ImageId, const ui::Rect&) override {}
        void drawText(ui::FontId, std::string_view, const ui::Rect&, ui::TextAlign,
            const ui::Color&) override {}
        void pushClip(const ui::Rect&) override {}
        void popClip() override {}
    };

    bool RectsOverlap(const ui::Rect& a, const ui::Rect& b)
    {
        return a.x < b.x + b.width && b.x < a.x + a.width
            && a.y < b.y + b.height && b.y < a.y + a.height;
    }

    bool PointInHealingSegment(float x, float y, float centerX, int place)
    {
        const float dx = x - centerX;
        const float dy = JonesWeaponWheelLayout::kCenterY - y;
        const float radius = std::hypot(dx, dy);
        if ( radius < JonesWeaponWheelLayout::kInnerRadius
            || radius > JonesWeaponWheelLayout::kOuterRadius ) return false;
        const float angle = std::atan2(dx, dy) * 180.0f / 3.14159265358979323846f;
        const float diff = std::remainder(angle - static_cast<float>(place) * kStepDegrees,
            360.0f);
        return std::fabs(diff) <= JonesWeaponWheelLayout::HalfAngleDegrees(kStepDegrees);
    }

    ui::Rect OldSetIconRect(float canvasWidth, float pixelScale, float scale, int place)
    {
        using namespace JonesWeaponWheelLayout;
        const Geometry geometry = MakeGeometry(canvasWidth, pixelScale);
        const float angle = PlaceAngleDegrees(place, JONESHEALTHPAGE_NUMPLACES,
            kStepDegrees) * kDegreesToRadians;
        const float x = geometry.centerX + 97.0f * std::sin(angle);
        const float y = geometry.centerY - 97.0f * std::cos(angle);
        const std::uint32_t pixels = PixelSize(12.0f, geometry.pixelScale);
        return ScaledRect(PixelRect(x, y, pixels, geometry.pixelScale), geometry, scale);
    }

    struct SetIconTest
    {
        SettingsTestContext testContext;
        render::NullDevice device;
        std::unique_ptr<uirender::RenderPainter> painter;
        JonesControlsScheme scheme{};
        std::uint32_t nextGamepad = 1u;

        SetIconTest()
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
        }

        ~SetIconTest()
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

TEST_CASE("the set healing item icon sits on the count line at every place and size")
{
    SetIconTest test;
    test.OpenHealingPage();
    test.BindHealthIcon();
    IconLoad load;
    JonesHudWidgetFrame frame{
        *test.painter,
        test.testContext.context,
        0,
        640.0f,
        480.0f,
        1.0f,
        &LoadTestIcon,
        &load,
        nullptr,
        nullptr,
    };
    JonesWeaponWheelHealthHint_Prepare(frame);
    REQUIRE(load.calls >= 1);
    REQUIRE(JonesWeaponWheelHealthHint_GetHealthIcon() != 0);

    FixedFontPainter countPainter;
    const ui::FontId countFont = 2u;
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
        for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
        {
            for ( int marked = 0; marked < 2; ++marked )
            {
                test.OpenHealingPage();
                test.SetPlace(place, 2, true, true);
                test.HealthSnapshot().setItem = sithHealthChoice_aItems[place];
                test.HealthSnapshot().pointedPlace = marked ? place : -1;
                test.HealthSnapshot().bHasPointed = marked != 0;

                JonesHealthPageSegmentForTest aSegments[JONESHEALTHPAGE_NUMPLACES];
                REQUIRE(JonesHealthPageWidget_DescribeForTest(canvasWidth, pixelScale,
                    aSegments, JONESHEALTHPAGE_NUMPLACES) == JONESHEALTHPAGE_NUMPLACES);
                const JonesHealthPageSetIconForTest setIcon =
                    JonesHealthPageWidget_SetIconForTest(countPainter, countFont,
                        canvasWidth, pixelScale, 1.0f);
                REQUIRE(setIcon.bHasIcon);
                CHECK(setIcon.place == place);
                CHECK(setIcon.itemId == sithHealthChoice_aItems[place]);

                // Whole pixels, 18 units in size, and the count-line centre offset rule.
                for ( float value : { setIcon.rect.x * pixelScale,
                    setIcon.rect.y * pixelScale, setIcon.rect.width * pixelScale,
                    setIcon.rect.height * pixelScale } )
                {
                    CHECK(std::fabs(value - std::round(value)) < 1.0e-3f);
                }
                const float expectedSize = static_cast<float>(
                    JonesWeaponWheelLayout::PixelSize(18.0f, pixelScale));
                CHECK(setIcon.rect.width * pixelScale == doctest::Approx(expectedSize));
                CHECK(setIcon.rect.height * pixelScale == doctest::Approx(expectedSize));
                const JonesHealthPageSegmentForTest& setSegment = aSegments[place];
                const float countCenterX =
                    setSegment.countRect.x + setSegment.countRect.width * 0.5f;
                const float countCenterY = setSegment.countRect.y + kCountLineHeight * 0.5f;
                const float expectedOffset = place >= 3 ? 24.0f : -24.0f;
                const float tolerance = 0.51f / pixelScale;
                CHECK(std::fabs(setIcon.rect.x + setIcon.rect.width * 0.5f
                    - (countCenterX + expectedOffset)) <= tolerance);
                CHECK(std::fabs(setIcon.rect.y + setIcon.rect.height * 0.5f
                    - countCenterY) <= tolerance);
                if ( marked )
                {
                    const ui::Rect oldRect =
                        OldSetIconRect(canvasWidth, pixelScale, 1.0f, place);
                    CHECK(RectsOverlap(oldRect, setSegment.iconRect));
                }

                // Neither item picture, nor counts "2" and "99", overlaps the badge.
                for ( int other = 0; other < JONESHEALTHPAGE_NUMPLACES; ++other )
                {
                    CHECK_FALSE(RectsOverlap(setIcon.rect, aSegments[other].iconRect));
                    for ( const char* pCount : { "2", "99" } )
                    {
                        const float textWidth =
                            countPainter.measureText(countFont, pCount).width;
                        const float textCenterX = aSegments[other].countRect.x
                            + aSegments[other].countRect.width * 0.5f;
                        const ui::Rect textRect{
                            textCenterX - textWidth * 0.5f,
                            aSegments[other].countRect.y,
                            textWidth,
                            kCountLineHeight,
                        };
                        CHECK_FALSE(RectsOverlap(setIcon.rect, textRect));
                    }
                }
                // No corner enters another segment, and every corner stays in the ring.
                auto checkCorner = [&](float x, float y)
                {
                    const float dx = std::fabs(x - centerX);
                    const float dy = std::fabs(y - JonesWeaponWheelLayout::kCenterY);
                    const float radius = std::hypot(dx, dy);
                    const float minInner = (marked != 0 && place == 0)
                        ? JonesWeaponWheelLayout::kInnerRadius - 1.5f
                        : JonesWeaponWheelLayout::kInnerRadius;
                    CHECK(radius >= minInner - 1.0e-3f);
                    CHECK(radius <= JonesWeaponWheelLayout::kOuterRadius + 1.0e-3f);
                    CHECK(radius > JonesWeaponWheelLayout::kDiscRadius);
                    for ( int other = 0; other < JONESHEALTHPAGE_NUMPLACES; ++other )
                    {
                        if ( other != place ) CHECK_FALSE(
                            PointInHealingSegment(x, y, centerX, other));
                    }
                };
                const ui::Rect& rect = setIcon.rect;
                checkCorner(rect.x, rect.y);
                checkCorner(rect.x + rect.width, rect.y);
                checkCorner(rect.x, rect.y + rect.height);
                checkCorner(rect.x + rect.width, rect.y + rect.height);
            }
        }
    }

    // Automatic and invalid set items show no badge.
    test.OpenHealingPage();
    auto setItemIcon = [&](int item)
    {
        test.HealthSnapshot().setItem = item;
        return JonesHealthPageWidget_SetIconForTest(countPainter, countFont,
            640.0f, 1.0f, 1.0f);
    };
    CHECK(setItemIcon(0).place == -1);
    CHECK_FALSE(setItemIcon(0).bHasIcon);
    CHECK(setItemIcon(999).place == -1);
}

TEST_CASE("the count uses the name colour only on a marked usable place")
{
    SetIconTest test;
    test.OpenHealingPage();
    test.SetPlace(0, 2, true, true);
    test.SetPlace(1, 2, true, false);
    JonesHealthChoiceSnapshot& snapshot = test.HealthSnapshot();
    snapshot.pointedPlace = 0;
    snapshot.bHasPointed = true;
    JonesHealthPageSegmentForTest aSegments[JONESHEALTHPAGE_NUMPLACES];
    auto describe = [&]()
    {
        REQUIRE(JonesHealthPageWidget_DescribeForTest(640.0f, 1.0f, aSegments,
            JONESHEALTHPAGE_NUMPLACES) == JONESHEALTHPAGE_NUMPLACES);
    };
    describe();
    CHECK(aSegments[0].bPointed);
    CHECK(aSegments[0].bUsable);
    CHECK(aSegments[0].countColor == JonesWeaponWheelCanvas::kNameTint);
    CHECK(aSegments[1].countColor == JonesWeaponWheelCanvas::kCountTint);
    snapshot.pointedPlace = 1; // marked, not usable
    describe();
    CHECK(aSegments[1].bPointed);
    CHECK_FALSE(aSegments[1].bUsable);
    CHECK(aSegments[1].countColor == JonesWeaponWheelCanvas::kCountTint);
    CHECK(aSegments[0].countColor == JonesWeaponWheelCanvas::kCountTint);
    snapshot.pointedPlace = -1; // usable but not marked
    snapshot.bHasPointed = false;
    describe();
    CHECK_FALSE(aSegments[0].bPointed);
    CHECK(aSegments[0].bUsable);
    CHECK(aSegments[0].countColor == JonesWeaponWheelCanvas::kCountTint);
}
