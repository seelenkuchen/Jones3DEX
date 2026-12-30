// Added: the keyboard weapon wheel's badges: the healing page's set-item badge chooses the pad
// icon or the Health key icon by opener (and follows a rebound or unbound Health key), the Q
// badge marks the place of the weapon a tap of Q draws, and the latched opener keeps the icons
// through the closing fade.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesHealthPageWidget.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelSlotsHint.h>

#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithWeaponSlots.h>

#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>
#include <babylon/render/NullDevice.h>
#include <babylon/ui/NullPainter.h>
#include <babylon/uirender/RenderPainter.h>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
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
        std::map<std::string, ui::ImageId> ids;
        int calls = 0;
    };

    ui::ImageId LoadTestIcon(void* pUser, const char* pPath)
    {
        IconLoad* pLoad = static_cast<IconLoad*>(pUser);
        ++pLoad->calls;
        const std::string path = pPath ? pPath : "";
        pLoad->paths.push_back(path);
        auto it = pLoad->ids.find(path);
        if ( it != pLoad->ids.end() )
        {
            return it->second;
        }
        const ui::ImageId id = static_cast<ui::ImageId>(100 + pLoad->ids.size());
        pLoad->ids[path] = id;
        return id;
    }

    bool HasPath(const IconLoad& load, const std::string& path)
    {
        for ( const std::string& loaded : load.paths )
        {
            if ( loaded == path )
            {
                return true;
            }
        }
        return false;
    }

    struct BadgeTest
    {
        SettingsTestContext testContext;
        render::NullDevice device;
        std::unique_ptr<uirender::RenderPainter> painter;
        JonesControlsScheme scheme{};
        std::uint32_t nextGamepad = 1u;

        BadgeTest()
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
            JonesWeaponWheelSlotsHint_SetSchemeForTest(&scheme);
            JonesWeaponWheelHealthHint_SetSchemeForTest(&scheme);
            JonesHealthPageWidget_Reset();
            sithWeaponSlots_Reset();
            sithHealthChoice_Reset();
            sithHealthChoice_SetActive(true);
            std::memset(&scheme, 0, sizeof(scheme));
        }

        ~BadgeTest()
        {
            JonesWeaponWheelSlotsHint_SetSchemeForTest(nullptr);
            JonesWeaponWheelHealthHint_SetSchemeForTest(nullptr);
            JonesWeaponWheelSlotsHint_Reset();
            JonesWeaponWheelHealthHint_Reset();
            JonesWeaponWheelGame_SetKeyboardActiveForTest(false, false);
            JonesWeaponWheelGame_SetOpenedByPadForTest(false, false);
            JonesWeaponWheelGame_SetActiveForTest(false, false);
            JonesWeaponWheelGame_Reset();
            sithWeaponSlots_Reset();
            sithHealthChoice_Reset();
            sithHealthChoice_SetActive(false);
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

        void BindPadHealthAndLighter(void)
        {
            EmptyScheme();
            Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
            Bind(JONESCONTROL_ACTION_TOGGLELIGHT, kPadEast);
        }

        void BindPadSlots(void)
        {
            EmptyScheme();
            Bind(JONESCONTROL_ACTION_PREVWEAPON, kPadSouth);
            Bind(JONESCONTROL_ACTION_NEXTWEAPON, kPadEast);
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

        JonesWeaponWheelSnapshot& Snapshot()
        {
            return *const_cast<JonesWeaponWheelSnapshot*>(
                JonesWeaponWheelGame_GetSnapshot());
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
            WheelState().pointedPlace = 2;
            WheelState().bHasPointed = true;
            Snapshot() = JonesWeaponWheelSnapshot{};
            Snapshot().bValid = true;
            Snapshot().pointedPlace = 2;
            for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
            {
                Snapshot().aPlaces[i].bFound = true;
                Snapshot().aPlaces[i].bUsable = true;
                Snapshot().aPlaces[i].count = JONESWEAPONWHEEL_COUNT_NONE;
            }
        }

        void CloseWheel(void)
        {
            WheelState().bOpen = false;
        }

        void SetHealthPage(int setItem, bool bPointed, int pointedPlace, bool bCarried)
        {
            JonesHealthChoiceSnapshot& snapshot = HealthSnapshot();
            snapshot = JonesHealthChoiceSnapshot{};
            snapshot.bValid = true;
            snapshot.bPageShown = true;
            snapshot.bHasPointed = bPointed;
            snapshot.pointedPlace = pointedPlace;
            snapshot.setItem = setItem;
            for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
            {
                snapshot.aPlaces[place].itemId = sithHealthChoice_aItems[place];
                snapshot.aPlaces[place].count = 1;
                snapshot.aPlaces[place].bCarried = bCarried && place == pointedPlace;
                snapshot.aPlaces[place].bUsable = bCarried && place == pointedPlace;
            }
        }

        void CloseHealthPage(void)
        {
            HealthSnapshot() = JonesHealthChoiceSnapshot{};
            HealthSnapshot().pointedPlace = -1;
        }

        JonesHudWidgetFrame Frame(IconLoad* pLoad)
        {
            return JonesHudWidgetFrame{
                *painter,
                testContext.context,
                0,
                640.0f,
                480.0f,
                1.0f,
                &LoadTestIcon,
                pLoad,
                nullptr,
                nullptr,
            };
        }

        void PrepareHealth(IconLoad* pLoad)
        {
            JonesHudWidgetFrame frame = Frame(pLoad);
            JonesWeaponWheelHealthHint_Prepare(frame);
        }

        void PrepareSlots(IconLoad* pLoad)
        {
            JonesHudWidgetFrame frame = Frame(pLoad);
            JonesWeaponWheelSlotsHint_Prepare(frame);
        }

        JonesHealthPageSetIconForTest SetIcon(void)
        {
            ui::NullPainterDesc desc;
            desc.glyphWidth = 8.0f;
            desc.lineHeight = 14.0f;
            ui::NullPainter nullPainter(desc);
            return JonesHealthPageWidget_SetIconForTest(nullPainter, 1u, 640.0f, 1.0f, 1.0f);
        }

        std::vector<JonesWeaponWheelAssignedIconForTest> DescribeAssigned(void)
        {
            JonesWeaponWheelAssignedIconForTest aIcons[JONESWEAPONWHEEL_NUMPLACES];
            const std::size_t count = JonesWeaponWheelSlotsHint_DescribeAssignedForTest(
                640.0f, 1.0f, 1.0f, aIcons, JONESWEAPONWHEEL_NUMPLACES);
            return std::vector<JonesWeaponWheelAssignedIconForTest>(aIcons, aIcons + count);
        }
    };
}

TEST_CASE("the healing set badge uses the pad icon or the Health key icon by opener")
{
    BadgeTest test;
    test.BindPadHealthAndLighter();
    test.Bind(JONESCONTROL_ACTION_HEALTH, STDKEY_H);
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenWheel();
    test.SetHealthPage(sithHealthChoice_aItems[1], true, 1, true);

    const std::string padPath = JonesUiButtonLayout_GetPromptIconPath(kPadSouth,
        JonesUiButtonLayoutDevice::Controller, "xbox");
    const std::string keyPath = JonesUiButtonLayout_GetPromptIconPath(STDKEY_H,
        JonesUiButtonLayoutDevice::KeyboardMouse, nullptr);

    // Pad-opened: the pad health icon, at the count line.
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
    IconLoad load;
    test.PrepareHealth(&load);
    CHECK(HasPath(load, padPath));
    CHECK_FALSE(HasPath(load, keyPath));
    const ui::ImageId padIcon = JonesWeaponWheelHealthHint_GetHealthIcon();
    REQUIRE(padIcon != 0);
    CHECK(padIcon == load.ids[padPath]);
    const JonesHealthPageSetIconForTest padSet = test.SetIcon();
    CHECK(padSet.place == 1);
    CHECK(padSet.bHasIcon);
    CHECK(padSet.icon == padIcon);

    // Keyboard-opened: the Health key's icon in the same place and size.
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);
    const int padCalls = load.calls;
    test.PrepareHealth(&load);
    CHECK(HasPath(load, keyPath));
    CHECK(load.calls > padCalls);
    const ui::ImageId keyIcon = JonesWeaponWheelHealthHint_GetHealthIcon();
    REQUIRE(keyIcon != 0);
    CHECK(keyIcon == load.ids[keyPath]);
    CHECK(keyIcon != padIcon);
    const JonesHealthPageSetIconForTest keySet = test.SetIcon();
    CHECK(keySet.place == padSet.place);
    CHECK(keySet.bHasIcon);
    CHECK(keySet.icon == keyIcon);
    CHECK(keySet.rect.x == doctest::Approx(padSet.rect.x));
    CHECK(keySet.rect.y == doctest::Approx(padSet.rect.y));
    CHECK(keySet.rect.width == doctest::Approx(padSet.rect.width));
    CHECK(keySet.rect.height == doctest::Approx(padSet.rect.height));

    // Automatic: no badge at all, on either opener.
    test.SetHealthPage(0, true, 1, true);
    const JonesHealthPageSetIconForTest automatic = test.SetIcon();
    CHECK(automatic.place == -1);
    CHECK_FALSE(automatic.bHasIcon);
}

TEST_CASE("a rebound Health key badge follows the keyboard binding and an unbound one is hidden")
{
    BadgeTest test;
    test.BindPadHealthAndLighter();
    test.Bind(JONESCONTROL_ACTION_HEALTH, STDKEY_J);
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenWheel();
    test.SetHealthPage(sithHealthChoice_aItems[1], true, 1, true);
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);

    const std::string reboundPath = JonesUiButtonLayout_GetPromptIconPath(STDKEY_J,
        JonesUiButtonLayoutDevice::KeyboardMouse, nullptr);
    const std::string defaultPath = JonesUiButtonLayout_GetPromptIconPath(STDKEY_H,
        JonesUiButtonLayoutDevice::KeyboardMouse, nullptr);
    IconLoad reboundLoad;
    test.PrepareHealth(&reboundLoad);
    CHECK(HasPath(reboundLoad, reboundPath));
    CHECK_FALSE(HasPath(reboundLoad, defaultPath));
    const ui::ImageId reboundIcon = JonesWeaponWheelHealthHint_GetHealthIcon();
    REQUIRE(reboundIcon != 0);
    CHECK(reboundIcon == reboundLoad.ids[reboundPath]);
    CHECK(test.SetIcon().icon == reboundIcon);

    // No keyboard HEALTH binding: the badge has no icon, while the mouse hints still load.
    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
    IconLoad unboundLoad;
    test.PrepareHealth(&unboundLoad);
    CHECK_FALSE(HasPath(unboundLoad, reboundPath));
    CHECK_FALSE(HasPath(unboundLoad, defaultPath));
    CHECK(HasPath(unboundLoad,
        "prompts/keyboard/Mouse_Right_Key_Dark.png"));
    CHECK(HasPath(unboundLoad,
        "prompts/keyboard/Mouse_Middle_Key_Dark.png"));
    CHECK(JonesWeaponWheelHealthHint_GetHealthIcon() == 0);
    const JonesHealthPageSetIconForTest unboundSet = test.SetIcon();
    CHECK(unboundSet.place == 1);
    CHECK_FALSE(unboundSet.bHasIcon);
}

TEST_CASE("the Q badge sits on the drawn weapon place at the assigned icon geometry")
{
    BadgeTest test;
    test.OpenWheel();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, true);

    const std::string qPath = "prompts/keyboard/Q_Key_Dark.png";
    const struct
    {
        SithWeaponId weapon;
        int place;
    } aCases[] = {
        { SITHWEAPON_MAUSER, 3 },      // weapon in hand
        { SITHWEAPON_SHOTGUN, 6 },     // empty hands, the last weapon
        { SITHWEAPON_MACHETE, 10 },    // under water
        { SITHWEAPON_PISTOL, 1 },
    };

    ui::Rect qPistolRect{};
    for ( size_t i = 0; i < STD_ARRAYLEN(aCases); ++i )
    {
        test.Snapshot().drawWeapon = aCases[i].weapon;
        IconLoad load;
        test.PrepareSlots(&load);
        CHECK(HasPath(load, qPath));
        const std::vector<JonesWeaponWheelAssignedIconForTest> icons =
            test.DescribeAssigned();
        REQUIRE(icons.size() == 1u);
        CHECK(icons[0].bQBadge);
        CHECK(icons[0].place == aCases[i].place);
        CHECK(icons[0].weaponId == (int)aCases[i].weapon);
        CHECK(icons[0].slot == (int)SITHWEAPONSLOT_NUM);
        CHECK(icons[0].bHasIcon);
        CHECK(icons[0].rect.width == doctest::Approx(12.0f));
        CHECK(icons[0].rect.height == doctest::Approx(12.0f));
        if ( aCases[i].weapon == SITHWEAPON_PISTOL )
        {
            qPistolRect = icons[0].rect;
        }
    }

    // The same place and rectangle the pad's assigned-slot icon uses.
    test.BindPadSlots();
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, false);
    test.Snapshot().drawWeapon = SITHWEAPON_SHOTGUN;
    IconLoad padLoad;
    test.PrepareSlots(&padLoad);
    const std::vector<JonesWeaponWheelAssignedIconForTest> padIcons =
        test.DescribeAssigned();
    REQUIRE(padIcons.size() == 1u);
    CHECK_FALSE(padIcons[0].bQBadge);
    CHECK(padIcons[0].place == 1);
    CHECK(padIcons[0].slot == (int)SITHWEAPONSLOT_LEFT);
    CHECK(padIcons[0].rect.x == doctest::Approx(qPistolRect.x));
    CHECK(padIcons[0].rect.y == doctest::Approx(qPistolRect.y));
    CHECK(padIcons[0].rect.width == doctest::Approx(qPistolRect.width));
    CHECK(padIcons[0].rect.height == doctest::Approx(qPistolRect.height));
    CHECK_FALSE(HasPath(padLoad, qPath));
    sithWeaponSlots_Reset();
}

TEST_CASE("the Q badge hides when the drawn weapon is missing, off the wheel or Q is off")
{
    BadgeTest test;
    test.OpenWheel();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, true);
    test.Snapshot().drawWeapon = SITHWEAPON_PISTOL;

    IconLoad load;
    test.PrepareSlots(&load);
    REQUIRE(test.DescribeAssigned().size() == 1u);

    // The weapon's place was not found.
    test.Snapshot().aPlaces[1].bFound = false;
    CHECK(test.DescribeAssigned().empty());
    test.Snapshot().aPlaces[1].bFound = true;

    // Weapons that are not places on the wheel.
    test.Snapshot().drawWeapon = SITHWEAPON_ZIPPO;
    CHECK(test.DescribeAssigned().empty());
    test.Snapshot().drawWeapon = SITHWEAPON_NO_WEAPON;
    CHECK(test.DescribeAssigned().empty());
    test.Snapshot().drawWeapon = SITHWEAPON_COMFISTS;
    CHECK(test.DescribeAssigned().empty());
    test.Snapshot().drawWeapon = SITHWEAPON_PISTOL;
    REQUIRE(test.DescribeAssigned().size() == 1u);

    // Q's part is off (Q bound to an action): no Q badge.
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, false);
    CHECK(test.DescribeAssigned().empty());
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, true);

    // The healing page shows no Q badge.
    test.SetHealthPage(0, false, -1, false);
    CHECK(test.DescribeAssigned().empty());
}

TEST_CASE("pad-opened wheels keep their slot icons and get no Q badge")
{
    BadgeTest test;
    test.BindPadSlots();
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenWheel();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, true);
    test.Snapshot().drawWeapon = SITHWEAPON_PISTOL;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);

    IconLoad load;
    test.PrepareSlots(&load);
    const std::vector<JonesWeaponWheelAssignedIconForTest> icons =
        test.DescribeAssigned();
    REQUIRE(icons.size() == 2u);
    for ( const JonesWeaponWheelAssignedIconForTest& icon : icons )
    {
        CHECK_FALSE(icon.bQBadge);
        CHECK((icon.slot == (int)SITHWEAPONSLOT_LEFT
            || icon.slot == (int)SITHWEAPONSLOT_RIGHT));
    }
    CHECK(icons[0].place == 1);
    CHECK(icons[1].place == 6);
    CHECK_FALSE(HasPath(load, "prompts/keyboard/Q_Key_Dark.png"));

    // With no slot assigned the pad wheel draws no icon at all, though drawWeapon is set.
    sithWeaponSlots_Reset();
    CHECK(test.DescribeAssigned().empty());
}

TEST_CASE("the latched opener keeps the badge icons through the fade")
{
    BadgeTest test;
    test.BindPadSlots();
    test.BindPadHealthAndLighter();
    test.Bind(JONESCONTROL_ACTION_HEALTH, STDKEY_H);
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenWheel();
    test.SetHealthPage(sithHealthChoice_aItems[1], true, 1, true);
    test.Snapshot().drawWeapon = SITHWEAPON_PISTOL;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);

    const std::string padHealthPath = JonesUiButtonLayout_GetPromptIconPath(kPadSouth,
        JonesUiButtonLayoutDevice::Controller, "xbox");
    const std::string keyHealthPath = JonesUiButtonLayout_GetPromptIconPath(STDKEY_H,
        JonesUiButtonLayoutDevice::KeyboardMouse, nullptr);

    // A pad-opened wheel closes and starts fading; switching the live opener does not swap
    // the Health badge icon.
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, false);
    IconLoad padLoad;
    test.PrepareHealth(&padLoad);
    const ui::ImageId padIcon = JonesWeaponWheelHealthHint_GetHealthIcon();
    REQUIRE(padIcon == padLoad.ids[padHealthPath]);

    test.CloseWheel();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, true);
    IconLoad fadeLoad;
    test.PrepareHealth(&fadeLoad);
    test.PrepareSlots(&fadeLoad);
    CHECK(HasPath(fadeLoad, padHealthPath));
    CHECK_FALSE(HasPath(fadeLoad, keyHealthPath));
    CHECK_FALSE(HasPath(fadeLoad, "prompts/keyboard/Q_Key_Dark.png"));
    CHECK(JonesWeaponWheelHealthHint_GetHealthIcon() == padIcon);
    CHECK(test.SetIcon().icon == padIcon);

    // A keyboard-opened wheel closes and starts fading; switching to pad does not swap the
    // Health badge icon or the Q badge.
    test.OpenWheel();
    test.CloseHealthPage();
    test.Snapshot().drawWeapon = SITHWEAPON_PISTOL;
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, true);
    IconLoad keyLoad;
    test.PrepareHealth(&keyLoad);
    test.PrepareSlots(&keyLoad);
    const ui::ImageId keyIcon = JonesWeaponWheelHealthHint_GetHealthIcon();
    REQUIRE(keyIcon == keyLoad.ids[keyHealthPath]);
    REQUIRE(test.DescribeAssigned().size() == 1u);
    CHECK(test.DescribeAssigned()[0].bQBadge);

    test.CloseWheel();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, true);
    IconLoad keyFadeLoad;
    test.PrepareHealth(&keyFadeLoad);
    test.PrepareSlots(&keyFadeLoad);
    CHECK(HasPath(keyFadeLoad, keyHealthPath));
    CHECK_FALSE(HasPath(keyFadeLoad, padHealthPath));
    CHECK(HasPath(keyFadeLoad, "prompts/keyboard/Q_Key_Dark.png"));
    CHECK(JonesWeaponWheelHealthHint_GetHealthIcon() == keyIcon);
    const std::vector<JonesWeaponWheelAssignedIconForTest> keyFadeIcons =
        test.DescribeAssigned();
    REQUIRE(keyFadeIcons.size() == 1u);
    CHECK(keyFadeIcons[0].bQBadge);
    CHECK(keyFadeIcons[0].place == 1);

    // A pad-opened wheel's assigned-slot icon also stays during its fade, with no Q badge.
    test.OpenWheel();
    test.CloseHealthPage();
    test.Snapshot().drawWeapon = SITHWEAPON_PISTOL;
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, false);
    IconLoad slotLoad;
    test.PrepareSlots(&slotLoad);
    REQUIRE(test.DescribeAssigned().size() == 1u);
    CHECK_FALSE(test.DescribeAssigned()[0].bQBadge);
    CHECK(test.DescribeAssigned()[0].place == 1);

    test.CloseWheel();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, true);
    IconLoad slotFadeLoad;
    test.PrepareSlots(&slotFadeLoad);
    CHECK_FALSE(HasPath(slotFadeLoad, "prompts/keyboard/Q_Key_Dark.png"));
    const std::vector<JonesWeaponWheelAssignedIconForTest> slotFadeIcons =
        test.DescribeAssigned();
    REQUIRE(slotFadeIcons.size() == 1u);
    CHECK_FALSE(slotFadeIcons[0].bQBadge);
    CHECK(slotFadeIcons[0].place == 1);
    sithWeaponSlots_Reset();
}
