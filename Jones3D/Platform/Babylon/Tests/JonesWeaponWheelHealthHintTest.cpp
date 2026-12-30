// Added: the weapon wheel's two hint lines on the weapon and healing pages: both languages,
// bound and unbound buttons, the marked-item rules, closed wheels, fitting below the ring at
// the four checked sizes, and drawing without loading icons.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelSlotsHint.h>

#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithWeaponSlots.h>

#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/stdControl.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>
#include <babylon/render/NullDevice.h>
#include <babylon/ui/NullPainter.h>
#include <babylon/uirender/RenderPainter.h>

#include <cmath>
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

    constexpr std::uint32_t kPadSouth = STDCONTROL_JOYSTICK_GETBUTTON(0, 0);
    constexpr std::uint32_t kPadEast  = STDCONTROL_JOYSTICK_GETBUTTON(0, 1);

    struct IconLoad
    {
        std::vector<std::string> paths;
        int calls = 0;
    };

    ui::ImageId LoadTestIcon(void* pUser, const char* pPath)
    {
        IconLoad* pLoad = static_cast<IconLoad*>(pUser);
        ++pLoad->calls;
        pLoad->paths.emplace_back(pPath ? pPath : "");
        return static_cast<ui::ImageId>(100 + pLoad->paths.size());
    }

    struct HintTest
    {
        SettingsTestContext testContext;
        render::NullDevice device;
        std::unique_ptr<uirender::RenderPainter> painter;
        JonesControlsScheme scheme{};
        std::uint32_t nextGamepad = 1u;

        HintTest()
        {
            testContext.context.pRenderDevice = &device;
            painter = std::make_unique<uirender::RenderPainter>(device);
            stdBabylonEvents_Reset();
            JonesUiText_SetLanguage(JonesUiLanguage::English);
            JonesWeaponWheelGame_Reset();
            JonesWeaponWheelGame_SetActiveForTest(true, true);
            JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
            JonesWeaponWheelSlotsHint_Reset();
            JonesWeaponWheelHealthHint_Reset();
            JonesWeaponWheelHealthHint_SetSchemeForTest(&scheme);
            std::memset(&scheme, 0, sizeof(scheme));
        }

        ~HintTest()
        {
            JonesWeaponWheelHealthHint_SetSchemeForTest(nullptr);
            JonesWeaponWheelSlotsHint_Reset();
            JonesWeaponWheelHealthHint_Reset();
            JonesWeaponWheelGame_SetOpenedByPadForTest(false, false);
            JonesWeaponWheelGame_SetActiveForTest(false, false);
            JonesWeaponWheelGame_Reset();
            JonesUiTest_SetString(nullptr, nullptr);
            JonesUiText_SetLanguage(JonesUiLanguage::English);
            stdBabylonEvents_Reset();
            painter.reset();
        }

        void EmptyScheme()
        {
            std::memset(&scheme, 0, sizeof(scheme));
        }

        void Bind(JonesControlActions action, std::size_t controlId)
        {
            REQUIRE(JonesControlSchemes_AddBinding(&scheme, action, controlId) == 1);
        }

        void BindHealthAndLighter(void)
        {
            EmptyScheme();
            Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
            Bind(JONESCONTROL_ACTION_TOGGLELIGHT, kPadEast);
        }
        void BindMask(int mask)
        {
            EmptyScheme();
            static const JonesControlActions aActions[] = {
                JONESCONTROL_ACTION_PREVWEAPON, JONESCONTROL_ACTION_NEXTWEAPON,
                JONESCONTROL_ACTION_HEALTH, JONESCONTROL_ACTION_TOGGLELIGHT,
            };
            for ( int i = 0; i < 4; ++i )
            {
                if ( (mask & (1 << i)) != 0 )
                {
                    Bind(aActions[i], STDCONTROL_JOYSTICK_GETBUTTON(0, i));
                }
            }
        }

        void SetWeaponMarked(int place, bool bFound)
        {
            JonesWeaponWheelSnapshot& snapshot = *const_cast<JonesWeaponWheelSnapshot*>(
                JonesWeaponWheelGame_GetSnapshot());
            snapshot = JonesWeaponWheelSnapshot{};
            snapshot.bValid = true;
            snapshot.pointedPlace = place;
            for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
            {
                snapshot.aPlaces[i].bFound = true;
                snapshot.aPlaces[i].bUsable = true;
                snapshot.aPlaces[i].count = JONESWEAPONWHEEL_COUNT_NONE;
            }
            snapshot.aPlaces[place].bFound = bFound;
            snapshot.aPlaces[place].bUsable = bFound;
            WheelState().pointedPlace = place;
            WheelState().bHasPointed = true;
        }

        void Gamepad(platform::GamepadType type)
        {
            input::InputState& input = stdBabylonEvents_InputState();
            const platform::GamepadId id = nextGamepad++;
            input.apply(platform::GamepadConnected{ id, type });
            input.apply(platform::GamepadButtonChanged{
                id, platform::GamepadButton::South, true });
            input.apply(platform::GamepadButtonChanged{
                id, platform::GamepadButton::South, false });
        }

        JonesWeaponWheelState& WheelState()
        {
            return *const_cast<JonesWeaponWheelState*>(JonesWeaponWheelGame_GetState());
        }

        JonesHealthChoiceSnapshot& HealthSnapshot()
        {
            return *const_cast<JonesHealthChoiceSnapshot*>(
                JonesHealthChoiceGame_GetSnapshot());
        }

        void OpenWheel(void)
        {
            WheelState() = JonesWeaponWheelState{};
            WheelState().bOpen = true;
        }

        void CloseWheel(void)
        {
            WheelState().bOpen = false;
        }

        void ClearHealthSnapshot(void)
        {
            HealthSnapshot() = JonesHealthChoiceSnapshot{};
            HealthSnapshot().pointedPlace = -1;
        }

        void SetHealingPage(bool bHasPointed, int pointedPlace, bool bCarried,
            int setItem, bool bPoisoned = false)
        {
            HealthSnapshot() = JonesHealthChoiceSnapshot{};
            JonesHealthChoiceSnapshot& snapshot = HealthSnapshot();
            snapshot.bValid = true;
            snapshot.bPageShown = true;
            snapshot.bHasPointed = bHasPointed;
            snapshot.pointedPlace = pointedPlace;
            snapshot.setItem = setItem;
            snapshot.bPoisoned = bPoisoned;
            for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
            {
                snapshot.aPlaces[place].itemId = sithHealthChoice_aItems[place];
                snapshot.aPlaces[place].count = 1;
                snapshot.aPlaces[place].bCarried = bCarried && place == pointedPlace;
                snapshot.aPlaces[place].bUsable = bCarried && place == pointedPlace;
            }
        }

        JonesHudWidgetFrame Frame(IconLoad* pLoad, float pixelScale = 1.0f)
        {
            return JonesHudWidgetFrame{
                *painter,
                testContext.context,
                0,
                640.0f,
                480.0f,
                pixelScale,
                &LoadTestIcon,
                pLoad,
                nullptr,
                nullptr,
            };
        }

        void Prepare(IconLoad* pLoad, float pixelScale = 1.0f)
        {
            JonesHudWidgetFrame frame = Frame(pLoad, pixelScale);
            JonesWeaponWheelHealthHint_Prepare(frame);
        }

        JonesWeaponWheelHealthHintLayoutForTest Describe(float canvasWidth = 640.0f)
        {
            ui::NullPainterDesc desc;
            desc.glyphWidth = 8.0f;
            desc.lineHeight = 16.0f;
            ui::NullPainter uiPainter(desc);
            return JonesWeaponWheelHealthHint_DescribeForTest(uiPainter, 1u, canvasWidth);
        }
    };
}

TEST_CASE("the weapon page names healing items on the second hint line")
{
    HintTest test;
    test.BindHealthAndLighter();
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenWheel();
    IconLoad load;
    test.Prepare(&load);

    JonesWeaponWheelHealthHintLayoutForTest layout = test.Describe();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK(layout.aLines[1].bShown);
    CHECK(layout.aLines[1].bBound);
    CHECK(layout.aLines[1].bHasIcon);
    CHECK(layout.aLines[1].text == "Healing items");
    CHECK(layout.aLines[1].backdrop.y == doctest::Approx(442.0f));
    CHECK(layout.aLines[1].backdrop.height == doctest::Approx(20.0f));
    CHECK(layout.aLines[1].iconRect.width == doctest::Approx(16.0f));
    CHECK(layout.aLines[1].iconRect.height == doctest::Approx(16.0f));
    CHECK(layout.aLines[1].iconRect.x < layout.aLines[1].textRect.x);
    CHECK(layout.aLines[1].textRect.x + layout.aLines[1].textRect.width
        <= layout.aLines[1].backdrop.x + layout.aLines[1].backdrop.width);

    JonesUiText_SetLanguage(JonesUiLanguage::German);
    layout = test.Describe();
    CHECK(layout.aLines[0].bShown == false);
    CHECK(layout.aLines[1].bShown);
    CHECK(layout.aLines[1].text == "Heilmittel");

    // Without a health binding the line is hidden.
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_TOGGLELIGHT, kPadEast);
    test.Prepare(&load);
    layout = test.Describe();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK_FALSE(layout.aLines[1].bShown);
    CHECK_FALSE(layout.aLines[1].bBound);
}

TEST_CASE("the healing page hint follows the mark, set item and bindings")
{
    HintTest test;
    test.BindHealthAndLighter();
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenWheel();
    IconLoad load;

    // A carried mark that is not the set item offers to set it.
    test.SetHealingPage(true, 1, true, 0);
    test.Prepare(&load);
    JonesWeaponWheelHealthHintLayoutForTest layout = test.Describe();
    CHECK(layout.aLines[0].bShown);
    CHECK(layout.aLines[0].text == "Set for quick healing");
    CHECK(layout.aLines[1].bShown);
    CHECK(layout.aLines[1].text == "Weapons");
    CHECK(layout.aLines[0].backdrop.y == doctest::Approx(422.0f));
    CHECK(layout.aLines[1].backdrop.y == doctest::Approx(442.0f));
    CHECK(layout.aLines[0].bHasIcon);
    CHECK(layout.aLines[1].bHasIcon);
    const std::string healthPath = JonesUiButtonLayout_GetPromptIconPath(kPadSouth,
        JonesUiButtonLayoutDevice::Controller, "xbox");
    const std::string lighterPath = JonesUiButtonLayout_GetPromptIconPath(kPadEast,
        JonesUiButtonLayoutDevice::Controller, "xbox");
    CHECK(layout.aLines[0].path == healthPath);
    CHECK(layout.aLines[1].path == lighterPath);

    JonesUiText_SetLanguage(JonesUiLanguage::German);
    layout = test.Describe();
    CHECK(layout.aLines[0].text == "F\xC3\xBCr Schnellheilung festlegen");
    CHECK(layout.aLines[1].text == "Waffen");

    // The already set item offers automatic, even when it is used up.
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    test.SetHealingPage(true, 1, true, sithHealthChoice_aItems[1]);
    layout = test.Describe();
    CHECK(layout.aLines[0].bShown);
    CHECK(layout.aLines[0].text == "Choose automatically");
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    layout = test.Describe();
    CHECK(layout.aLines[0].text == "Automatisch w\xC3\xA4hlen");

    JonesUiText_SetLanguage(JonesUiLanguage::English);
    test.SetHealingPage(true, 1, false, sithHealthChoice_aItems[1]);
    layout = test.Describe();
    CHECK(layout.aLines[0].bShown);
    CHECK(layout.aLines[0].text == "Choose automatically");

    // Not carried and not the set item: nothing would be set, so the first line hides.
    test.SetHealingPage(true, 1, false, 0);
    layout = test.Describe();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK(layout.aLines[1].bShown);

    // No mark hides the first line too.
    test.SetHealingPage(false, 1, true, 0);
    layout = test.Describe();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK(layout.aLines[1].bShown);
    test.SetHealingPage(true, -1, true, 0);
    layout = test.Describe();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK(layout.aLines[1].bShown);

    // Each line hides when its own button is unbound.
    test.SetHealingPage(true, 1, true, 0);
    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_TOGGLELIGHT, kPadEast);
    test.Prepare(&load);
    layout = test.Describe();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK(layout.aLines[1].bShown);

    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
    test.Prepare(&load);
    layout = test.Describe();
    CHECK(layout.aLines[0].bShown);
    CHECK_FALSE(layout.aLines[1].bShown);

    test.EmptyScheme();
    test.Prepare(&load);
    layout = test.Describe();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK_FALSE(layout.aLines[1].bShown);
}

TEST_CASE("a closed or inactive wheel shows no healing hint")
{
    HintTest test;
    test.BindHealthAndLighter();
    test.OpenWheel();
    test.SetHealingPage(true, 1, true, 0);
    IconLoad load;

    test.CloseWheel();
    test.Prepare(&load);
    JonesWeaponWheelHealthHintLayoutForTest layout = test.Describe();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK_FALSE(layout.aLines[1].bShown);

    // A keyboard-opened wheel closed likewise shows neither line.
    test.OpenWheel();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);
    test.Prepare(&load);
    test.CloseWheel();
    test.Prepare(&load);
    layout = test.Describe();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK_FALSE(layout.aLines[1].bShown);

    test.OpenWheel();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
    JonesWeaponWheelGame_SetActiveForTest(true, false);
    test.Prepare(&load);
    layout = test.Describe();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK_FALSE(layout.aLines[1].bShown);
}

TEST_CASE("the hint lines fit below the ring at every checked size and binding")
{
    HintTest test;
    test.Gamepad(platform::GamepadType::Xbox);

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

    ui::NullPainterDesc desc;
    desc.glyphWidth = 8.0f;
    desc.lineHeight = 16.0f;
    ui::NullPainter nullPainter(desc);

    for ( int page = 0; page < 2; ++page )
    {
        for ( int mask = 0; mask < 16; ++mask )
        {
            for ( size_t r = 0; r < STD_ARRAYLEN(aResolutions); ++r )
            {
                const float pixelScale = aResolutions[r].height / 480.0f;
                const float canvasWidth = 480.0f * aResolutions[r].width
                    / aResolutions[r].height;
                for ( int language = 0; language < 2; ++language )
                {
                    test.BindMask(mask);
                    test.OpenWheel();
                    test.SetWeaponMarked(2, true);
                    if ( page == 1 )
                    {
                        test.SetHealingPage(true, 1, true, 0);
                    }
                    else
                    {
                        test.ClearHealthSnapshot();
                    }
                    JonesUiText_SetLanguage(language == 0
                        ? JonesUiLanguage::English : JonesUiLanguage::German);
                    IconLoad load;
                    JonesHudWidgetFrame frame = test.Frame(&load, pixelScale);
                    frame.canvasWidth = canvasWidth;
                    JonesWeaponWheelSlotsHint_Prepare(frame);
                    JonesWeaponWheelHealthHint_Prepare(frame);

                    std::vector<babylon::ui::Rect> aRects;
                    JonesWeaponWheelHealthHintLayoutForTest layout = test.Describe(canvasWidth);
                    if ( page == 0 )
                    {
                        const JonesWeaponWheelSlotsHintLayoutForTest slots =
                            JonesWeaponWheelSlotsHint_DescribeForTest(
                                nullPainter, 1u, canvasWidth);
                        if ( slots.bShown )
                        {
                            aRects.push_back(slots.backdrop);
                        }
                        CHECK_FALSE(layout.aLines[0].bShown);
                        if ( layout.aLines[1].bShown )
                        {
                            aRects.push_back(layout.aLines[1].backdrop);
                        }
                    }
                    else
                    {
                        if ( layout.aLines[0].bShown )
                        {
                            aRects.push_back(layout.aLines[0].backdrop);
                        }
                        if ( layout.aLines[1].bShown )
                        {
                            aRects.push_back(layout.aLines[1].backdrop);
                        }
                    }

                    for ( const babylon::ui::Rect& rect : aRects )
                    {
                        CHECK(rect.x >= 0.0f);
                        CHECK(rect.x + rect.width <= canvasWidth);
                        CHECK(rect.y > JonesWeaponWheelLayout::kCenterY
                            + JonesWeaponWheelLayout::kOuterRadius);
                        CHECK(rect.y + rect.height <= 480.0f);
                    }
                    for ( size_t i = 0; i < aRects.size(); ++i )
                    {
                        for ( size_t j = i + 1; j < aRects.size(); ++j )
                        {
                            const babylon::ui::Rect& a = aRects[i];
                            const babylon::ui::Rect& b = aRects[j];
                            const bool bSeparate = a.y + a.height <= b.y
                                || b.y + b.height <= a.y;
                            CHECK(bSeparate);
                        }
                    }
                }
            }
        }
    }
}

TEST_CASE("the slots hint and icons hide on the healing page")
{
    HintTest test;
    test.BindMask(0x0F);
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenWheel();
    test.SetWeaponMarked(2, true);
    test.SetHealingPage(true, 1, true, 0);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);

    IconLoad load;
    JonesHudWidgetFrame frame = test.Frame(&load);
    JonesWeaponWheelSlotsHint_Prepare(frame);
    JonesWeaponWheelHealthHint_Prepare(frame);

    ui::NullPainterDesc desc;
    desc.glyphWidth = 8.0f;
    desc.lineHeight = 16.0f;
    ui::NullPainter painter(desc);
    CHECK_FALSE(JonesWeaponWheelSlotsHint_DescribeForTest(painter, 1u, 640.0f).bShown);
    JonesWeaponWheelAssignedIconForTest aIcons[4];
    CHECK(JonesWeaponWheelSlotsHint_DescribeAssignedForTest(
        640.0f, 1.0f, 1.0f, aIcons, 4u) == 0u);

    JonesWeaponWheelHealthHintLayoutForTest layout = test.Describe();
    CHECK(layout.aLines[0].bShown);
    CHECK(layout.aLines[1].bShown);
    sithWeaponSlots_Reset();
}

TEST_CASE("the health hint draws without loading icons")
{
    HintTest test;
    test.BindHealthAndLighter();
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenWheel();
    test.SetHealingPage(true, 2, true, 0);

    IconLoad load;
    test.Prepare(&load);
    CHECK(load.calls == 2);
    JonesHudWidgetFrame frame = test.Frame(&load);
    JonesWeaponWheelHealthHint_Draw(frame, 1.0f);
    CHECK(load.calls == 2);

    // The loaded health icon is the one the healing page's set-item badge uses.
    CHECK(JonesWeaponWheelHealthHint_GetHealthIcon() != 0);

    test.EmptyScheme();
    test.Prepare(&load);
    CHECK(JonesWeaponWheelHealthHint_GetHealthIcon() == 0);
}
