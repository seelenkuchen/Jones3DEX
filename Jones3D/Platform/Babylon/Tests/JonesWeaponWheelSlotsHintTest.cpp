// Added: the weapon wheel's slot hint line and assigned-place button icons: shown conditions,
// one or two bound buttons, English and German texts, icons following the binding and pad type,
// and assigned-place geometry.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelSlotsHint.h>

#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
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

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

    extern "C" void JonesUiTest_SetString(const char* pKey, const char* pValue);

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
        SithThing playerThing{};
        SithPlayer player{};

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
            JonesWeaponWheelSlotsHint_SetSchemeForTest(&scheme);
            sithWeaponSlots_Reset();

            playerThing.type = SITH_THING_PLAYER;
            playerThing.thingInfo.actorInfo.pPlayer = &player;
            sithPlayer_g_pLocalPlayerThing = &playerThing;
            sithInventory_ResetGlobals();
            sithHealthChoice_Reset();
            sithHealthChoice_SetActive(true);
        }

        ~HintTest()
        {
            JonesWeaponWheelSlotsHint_SetSchemeForTest(nullptr);
            JonesWeaponWheelSlotsHint_Reset();
            JonesWeaponWheelHealthHint_Reset();
            JonesWeaponWheelGame_SetOpenedByPadForTest(false, false);
            JonesWeaponWheelGame_SetActiveForTest(false, false);
            JonesWeaponWheelGame_Reset();
            sithWeaponSlots_Reset();
            sithHealthChoice_Reset();
            sithHealthChoice_SetActive(false);
            sithPlayer_g_pLocalPlayerThing = nullptr;
            sithInventory_ResetGlobals();
            JonesUiTest_SetString(nullptr, nullptr);
            JonesUiText_SetLanguage(JonesUiLanguage::English);
            stdBabylonEvents_Reset();
            painter.reset();
        }

        void DefaultScheme()
        {
            REQUIRE(JonesControlSchemes_SetDefaultScheme(&scheme, 4u) == 1);
        }

        void EmptyScheme()
        {
            std::memset(&scheme, 0, sizeof(scheme));
        }

        void Bind(JonesControlActions action, std::size_t controlId)
        {
            REQUIRE(JonesControlSchemes_AddBinding(&scheme, action, controlId) == 1);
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

        void SetPlaceFound(int place, bool bFound)
        {
            JonesWeaponWheelSnapshot& snapshot = *const_cast<JonesWeaponWheelSnapshot*>(
                JonesWeaponWheelGame_GetSnapshot());
            snapshot.aPlaces[place].bFound = bFound;
            snapshot.aPlaces[place].bUsable = bFound;
        }

        JonesWeaponWheelSnapshot& Snapshot()
        {
            return *const_cast<JonesWeaponWheelSnapshot*>(
                JonesWeaponWheelGame_GetSnapshot());
        }

        void OpenMarked(int place, bool bFound)
        {
            JonesWeaponWheelState& state =
                *const_cast<JonesWeaponWheelState*>(JonesWeaponWheelGame_GetState());
            JonesWeaponWheelSnapshot& snapshot = *const_cast<JonesWeaponWheelSnapshot*>(
                JonesWeaponWheelGame_GetSnapshot());
            state = JonesWeaponWheelState{};
            state.bOpen = true;
            state.pointedPlace = place;
            state.bHasPointed = true;
            snapshot = JonesWeaponWheelSnapshot{};
            snapshot.bValid = true;
            snapshot.pointedPlace = place;
            for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
            {
                snapshot.aPlaces[i].bFound = true;
                snapshot.aPlaces[i].bUsable = true;
                snapshot.aPlaces[i].count = JONESWEAPONWHEEL_COUNT_NONE;
            }
            if ( place >= 0 && place < JONESWEAPONWHEEL_NUMPLACES )
            {
                snapshot.aPlaces[place].bFound = bFound;
                snapshot.aPlaces[place].bUsable = bFound;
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
            JonesWeaponWheelSlotsHint_Prepare(frame);
        }

        JonesWeaponWheelSlotsHintLayoutForTest Describe(float canvasWidth = 640.0f)
        {
            ui::NullPainterDesc desc;
            desc.glyphWidth = 8.0f;
            desc.lineHeight = 16.0f;
            ui::NullPainter uiPainter(desc);
            return JonesWeaponWheelSlotsHint_DescribeForTest(uiPainter, 1u, canvasWidth);
        }

        void PrepareHealth(IconLoad* pLoad, float pixelScale = 1.0f)
        {
            JonesHudWidgetFrame frame = Frame(pLoad, pixelScale);
            JonesWeaponWheelHealthHint_Prepare(frame);
        }

        JonesWeaponWheelHealthHintLayoutForTest DescribeHealth(float canvasWidth = 640.0f)
        {
            ui::NullPainterDesc desc;
            desc.glyphWidth = 8.0f;
            desc.lineHeight = 16.0f;
            ui::NullPainter uiPainter(desc);
            return JonesWeaponWheelHealthHint_DescribeForTest(uiPainter, 1u, canvasWidth);
        }

        void CloseWheel()
        {
            JonesWeaponWheelState& state =
                *const_cast<JonesWeaponWheelState*>(JonesWeaponWheelGame_GetState());
            state.bOpen = false;
        }

        void SetHealthItem(int itemId, float amount, SithInventoryItemStatus status)
        {
            sithInventory_g_aTypes[itemId].flags =
                (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_REGISTERED
                    | SITHINVENTORY_TYPE_ITEM);
            player.aItems[itemId].amount = amount;
            player.aItems[itemId].status = status;
        }

        void SetHealthCarried(int itemId, bool bCarried)
        {
            SetHealthItem(itemId, bCarried ? 1.0f : 0.0f,
                bCarried ? SITHINVENTORY_ITEM_AVAILABLE : (SithInventoryItemStatus)0);
        }
    };
}

TEST_CASE("the hint shows with both buttons bound and a found marked weapon")
{
    HintTest test;
    test.DefaultScheme();
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenMarked(2, true);
    IconLoad load;
    JonesHudWidgetFrame frame = test.Frame(&load);
    JonesWeaponWheelSlotsHint_Prepare(frame);

    const JonesWeaponWheelSlotsHintLayoutForTest layout = test.Describe();
    CHECK(layout.bShown);
    CHECK(layout.bLeftBound);
    CHECK(layout.bRightBound);
    CHECK(layout.bHasLeftIcon);
    CHECK(layout.bHasRightIcon);
    CHECK(layout.bHasOr);
    CHECK(layout.prefixText == "Assign using");
    CHECK(layout.orText == "or");
    CHECK(load.calls == 2);

    CHECK(layout.backdrop.y + layout.backdrop.height * 0.5f == doctest::Approx(432.0f));
    CHECK(layout.backdrop.height == doctest::Approx(20.0f));
    CHECK(layout.leftIconRect.width == doctest::Approx(16.0f));
    CHECK(layout.leftIconRect.height == doctest::Approx(16.0f));
    CHECK(layout.rightIconRect.width == doctest::Approx(16.0f));
    CHECK(layout.rightIconRect.height == doctest::Approx(16.0f));
    CHECK(layout.prefixRect.x < layout.leftIconRect.x);
    CHECK(layout.leftIconRect.x < layout.orRect.x);
    CHECK(layout.orRect.x < layout.rightIconRect.x);
    CHECK(layout.rightIconRect.x + layout.rightIconRect.width
        <= layout.backdrop.x + layout.backdrop.width);
    CHECK(layout.backdrop.x >= 0.0f);
    CHECK(layout.backdrop.x + layout.backdrop.width <= 640.0f);
}

TEST_CASE("the hint hides when not found, unbound or inactive and handles one button")
{
    HintTest test;
    test.DefaultScheme();
    test.Gamepad(platform::GamepadType::Xbox);
    IconLoad load;

    test.OpenMarked(2, false);
    test.Prepare(&load);
    CHECK_FALSE(test.Describe().bShown);

    test.OpenMarked(2, true);
    test.EmptyScheme();
    test.Prepare(&load);
    CHECK_FALSE(test.Describe().bShown);

    // Only one button bound: no "or", one icon.
    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_PREVWEAPON, STDCONTROL_JOYSTICK_GETPOVLEFT(0, 0));
    test.Prepare(&load);
    JonesWeaponWheelSlotsHintLayoutForTest layout = test.Describe();
    CHECK(layout.bShown);
    CHECK(layout.bLeftBound);
    CHECK_FALSE(layout.bRightBound);
    CHECK_FALSE(layout.bHasOr);
    CHECK(layout.leftIconRect.width == doctest::Approx(16.0f));
    CHECK(layout.rightIconRect.width == 0.0f);

    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_NEXTWEAPON, STDCONTROL_JOYSTICK_GETPOVRIGHT(0, 0));
    test.Prepare(&load);
    layout = test.Describe();
    CHECK(layout.bShown);
    CHECK_FALSE(layout.bLeftBound);
    CHECK(layout.bRightBound);
    CHECK_FALSE(layout.bHasOr);
    CHECK(layout.rightIconRect.width == doctest::Approx(16.0f));
    CHECK(layout.leftIconRect.width == 0.0f);

    // Inactive pad feature: no hint even when bound and found.
    test.DefaultScheme();
    JonesWeaponWheelGame_SetActiveForTest(true, false);
    test.Prepare(&load);
    CHECK_FALSE(test.Describe().bShown);
}

TEST_CASE("the hint texts follow the menu language")
{
    HintTest test;
    test.DefaultScheme();
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenMarked(2, true);
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    IconLoad load;
    test.Prepare(&load);

    const JonesWeaponWheelSlotsHintLayoutForTest layout = test.Describe();
    CHECK(layout.bShown);
    CHECK(layout.prefixText == "Zuweisen mit");
    CHECK(layout.orText == "oder");
}

TEST_CASE("the hint icons follow the bound buttons and pad type")
{
    HintTest test;
    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_PREVWEAPON, kPadSouth);
    test.Bind(JONESCONTROL_ACTION_NEXTWEAPON, kPadEast);
    test.OpenMarked(2, true);

    test.Gamepad(platform::GamepadType::PlayStation);
    IconLoad psLoad;
    JonesHudWidgetFrame frame = test.Frame(&psLoad);
    JonesWeaponWheelSlotsHint_Prepare(frame);
    JonesWeaponWheelSlotsHintLayoutForTest layout = test.Describe();
    const std::string psLeft = JonesUiButtonLayout_GetPromptIconPath(kPadSouth,
        JonesUiButtonLayoutDevice::Controller, "ps5");
    const std::string psRight = JonesUiButtonLayout_GetPromptIconPath(kPadEast,
        JonesUiButtonLayoutDevice::Controller, "ps5");
    CHECK_FALSE(psLeft.empty());
    CHECK(layout.leftPath == psLeft);
    CHECK(layout.rightPath == psRight);
    REQUIRE(psLoad.paths.size() == 2u);
    CHECK(psLoad.paths[0] == psLeft);
    CHECK(psLoad.paths[1] == psRight);
    CHECK(psLeft.find("ps5") != std::string::npos);

    test.Gamepad(platform::GamepadType::Xbox);
    IconLoad xboxLoad;
    test.Prepare(&xboxLoad);
    layout = test.Describe();
    const std::string xboxLeft = JonesUiButtonLayout_GetPromptIconPath(kPadSouth,
        JonesUiButtonLayoutDevice::Controller, "xbox");
    CHECK(layout.leftPath == xboxLeft);
    CHECK(xboxLeft != psLeft);
    REQUIRE(xboxLoad.paths.size() == 2u);
    CHECK(xboxLoad.paths[0] == xboxLeft);
}

TEST_CASE("assigned places show their button icon at radius 97 in a 12 unit box")
{
    HintTest test;
    test.DefaultScheme();
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenMarked(2, true);
    IconLoad load;
    JonesHudWidgetFrame frame = test.Frame(&load);
    JonesWeaponWheelSlotsHint_Prepare(frame);

    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);   // place 1
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN); // place 6

    JonesWeaponWheelAssignedIconForTest aIcons[4];
    const std::size_t count = JonesWeaponWheelSlotsHint_DescribeAssignedForTest(
        640.0f, 1.0f, 1.0f, aIcons, 4u);
    REQUIRE(count == 2u);

    CHECK(aIcons[0].place == 1);
    CHECK(aIcons[0].slot == (int)SITHWEAPONSLOT_LEFT);
    CHECK(aIcons[0].weaponId == (int)SITHWEAPON_PISTOL);
    CHECK(aIcons[0].bHasIcon);
    CHECK(aIcons[1].place == 6);
    CHECK(aIcons[1].slot == (int)SITHWEAPONSLOT_RIGHT);
    CHECK(aIcons[1].weaponId == (int)SITHWEAPON_SHOTGUN);
    CHECK(aIcons[1].bHasIcon);

    for ( std::size_t i = 0; i < count; ++i )
    {
        CHECK(aIcons[i].rect.width == doctest::Approx(12.0f));
        CHECK(aIcons[i].rect.height == doctest::Approx(12.0f));
    }

    // Place 0's middle line is straight up from the centre, at radius 97.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN); // frees right
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_WHIP);     // place 0
    const std::size_t one = JonesWeaponWheelSlotsHint_DescribeAssignedForTest(
        640.0f, 1.0f, 1.0f, aIcons, 4u);
    REQUIRE(one == 1u);
    const float centerX = aIcons[0].rect.x + aIcons[0].rect.width * 0.5f;
    const float centerY = aIcons[0].rect.y + aIcons[0].rect.height * 0.5f;
    CHECK(std::fabs(centerX - 320.0f) <= 1.0f);
    CHECK(std::fabs(centerY - (233.0f - 97.0f)) <= 1.0f);

    // Scaling applies to the assigned icon like the rest of the wheel.
    const std::size_t scaled = JonesWeaponWheelSlotsHint_DescribeAssignedForTest(
        640.0f, 1.0f, 0.94f, aIcons, 4u);
    REQUIRE(scaled == 1u);
    const float scaledCenterX = aIcons[0].rect.x + aIcons[0].rect.width * 0.5f;
    const float scaledCenterY = aIcons[0].rect.y + aIcons[0].rect.height * 0.5f;
    CHECK(scaledCenterX == doctest::Approx(centerX));
    CHECK(scaledCenterY > centerY);
}

TEST_CASE("assigned places show no button icon when not found or the snapshot is invalid")
{
    HintTest test;
    test.DefaultScheme();
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenMarked(2, true);
    IconLoad load;
    test.Prepare(&load);

    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);   // place 1
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN); // place 6
    test.SetPlaceFound(1, false);
    test.SetPlaceFound(6, false);

    JonesWeaponWheelAssignedIconForTest aIcons[4];
    CHECK(JonesWeaponWheelSlotsHint_DescribeAssignedForTest(
        640.0f, 1.0f, 1.0f, aIcons, 4u) == 0u);
    CHECK(sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT) == SITHWEAPON_PISTOL);
    CHECK(sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT) == SITHWEAPON_SHOTGUN);

    // Only a found place draws its icon.
    test.SetPlaceFound(1, true);
    REQUIRE(JonesWeaponWheelSlotsHint_DescribeAssignedForTest(
        640.0f, 1.0f, 1.0f, aIcons, 4u) == 1u);
    CHECK(aIcons[0].place == 1);
    CHECK(aIcons[0].slot == (int)SITHWEAPONSLOT_LEFT);
    CHECK(aIcons[0].bHasIcon);

    // An invalid snapshot hides every assigned icon while the slots stay assigned.
    test.SetPlaceFound(6, true);
    test.Snapshot().bValid = false;
    CHECK(JonesWeaponWheelSlotsHint_DescribeAssignedForTest(
        640.0f, 1.0f, 1.0f, aIcons, 4u) == 0u);
    CHECK(sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT) == SITHWEAPON_PISTOL);
    CHECK(sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT) == SITHWEAPON_SHOTGUN);
}

TEST_CASE("the healing hint shows with a pad-opened wheel and a bound health button")
{
    HintTest test;
    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
    test.OpenMarked(2, true);
    sithHealthChoice_Restore(0);
    IconLoad load;
    test.PrepareHealth(&load);

    const JonesWeaponWheelHealthHintLayoutForTest layout = test.DescribeHealth();
    CHECK(layout.bShown);
    CHECK(layout.bBound);
    CHECK(layout.bHasIcon);
    CHECK_FALSE(layout.bDimmed);
    CHECK(layout.text == "Healing: Automatic");
    CHECK(layout.textColor.a == doctest::Approx(1.0f));
    CHECK(load.calls == 1);

    CHECK(layout.backdrop.y == doctest::Approx(442.0f));
    CHECK(layout.backdrop.height == doctest::Approx(20.0f));
    CHECK(layout.backdrop.y + layout.backdrop.height * 0.5f == doctest::Approx(452.0f));
    CHECK(layout.iconRect.width == doctest::Approx(16.0f));
    CHECK(layout.iconRect.height == doctest::Approx(16.0f));
    CHECK(layout.iconRect.x < layout.textRect.x);
    CHECK(layout.textRect.x + layout.textRect.width
        <= layout.backdrop.x + layout.backdrop.width);
    CHECK(layout.backdrop.x >= 0.0f);
    CHECK(layout.backdrop.x + layout.backdrop.width <= 640.0f);
}

TEST_CASE("the healing hint hides when unbound, keyboard-opened, closed or inactive")
{
    HintTest test;
    test.EmptyScheme();
    test.OpenMarked(2, true);
    IconLoad load;
    test.PrepareHealth(&load);
    CHECK_FALSE(test.DescribeHealth().bShown);
    CHECK(load.calls == 0);

    test.Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
    test.PrepareHealth(&load);
    CHECK(test.DescribeHealth().bShown);

    // Keyboard-opened wheel.
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);
    test.PrepareHealth(&load);
    CHECK_FALSE(test.DescribeHealth().bShown);

    JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
    test.PrepareHealth(&load);
    CHECK(test.DescribeHealth().bShown);

    // Closed wheel.
    test.CloseWheel();
    test.PrepareHealth(&load);
    CHECK_FALSE(test.DescribeHealth().bShown);

    test.OpenMarked(2, true);
    test.PrepareHealth(&load);
    CHECK(test.DescribeHealth().bShown);

    // Inactive pad feature.
    JonesWeaponWheelGame_SetActiveForTest(true, false);
    test.PrepareHealth(&load);
    CHECK_FALSE(test.DescribeHealth().bShown);
}

TEST_CASE("the healing hint stays below the hidden slot hint at the same place")
{
    HintTest test;
    test.DefaultScheme();
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenMarked(2, true);
    test.SetHealthCarried(39, true);
    IconLoad load;
    test.Prepare(&load);
    test.PrepareHealth(&load);

    const JonesWeaponWheelHealthHintLayoutForTest shown = test.DescribeHealth();
    const JonesWeaponWheelSlotsHintLayoutForTest firstShown = test.Describe();
    REQUIRE(shown.bShown);
    REQUIRE(firstShown.bShown);
    CHECK(shown.backdrop.y == doctest::Approx(
        firstShown.backdrop.y + firstShown.backdrop.height));
    CHECK(shown.backdrop.y > JonesWeaponWheelLayout::kCenterY
        + JonesWeaponWheelLayout::kOuterRadius);

    test.OpenMarked(2, false);
    test.PrepareHealth(&load);
    const JonesWeaponWheelHealthHintLayoutForTest hidden = test.DescribeHealth();
    CHECK_FALSE(test.Describe().bShown);
    CHECK(hidden.bShown);
    CHECK(hidden.backdrop.x == doctest::Approx(shown.backdrop.x));
    CHECK(hidden.backdrop.y == doctest::Approx(shown.backdrop.y));
    CHECK(hidden.backdrop.width == doctest::Approx(shown.backdrop.width));
    CHECK(hidden.backdrop.height == doctest::Approx(shown.backdrop.height));
    CHECK(hidden.iconRect.x == doctest::Approx(shown.iconRect.x));
    CHECK(hidden.iconRect.y == doctest::Approx(shown.iconRect.y));
    CHECK(hidden.textRect.x == doctest::Approx(shown.textRect.x));
    CHECK(hidden.textRect.y == doctest::Approx(shown.textRect.y));

    // Even an invalid snapshot leaves the healing line where it was.
    test.Snapshot().bValid = false;
    test.PrepareHealth(&load);
    const JonesWeaponWheelHealthHintLayoutForTest invalid = test.DescribeHealth();
    CHECK(invalid.bShown);
    CHECK(invalid.backdrop.x == doctest::Approx(shown.backdrop.x));
    CHECK(invalid.backdrop.y == doctest::Approx(shown.backdrop.y));
}

TEST_CASE("the healing hint icon follows the bound button and pad type")
{
    HintTest test;
    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
    test.OpenMarked(2, true);

    test.Gamepad(platform::GamepadType::PlayStation);
    IconLoad psLoad;
    test.PrepareHealth(&psLoad);
    JonesWeaponWheelHealthHintLayoutForTest layout = test.DescribeHealth();
    const std::string psPath = JonesUiButtonLayout_GetPromptIconPath(kPadSouth,
        JonesUiButtonLayoutDevice::Controller, "ps5");
    CHECK_FALSE(psPath.empty());
    CHECK(layout.path == psPath);
    REQUIRE(psLoad.paths.size() == 1u);
    CHECK(psLoad.paths[0] == psPath);
    CHECK(psPath.find("ps5") != std::string::npos);

    test.Gamepad(platform::GamepadType::Xbox);
    IconLoad xboxLoad;
    test.PrepareHealth(&xboxLoad);
    layout = test.DescribeHealth();
    const std::string xboxPath = JonesUiButtonLayout_GetPromptIconPath(kPadSouth,
        JonesUiButtonLayoutDevice::Controller, "xbox");
    CHECK(layout.path == xboxPath);
    CHECK(xboxPath != psPath);
    REQUIRE(xboxLoad.paths.size() == 1u);
    CHECK(xboxLoad.paths[0] == xboxPath);
}

TEST_CASE("the healing hint names every choice in English and German")
{
    HintTest test;
    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
    test.OpenMarked(2, true);
    IconLoad load;
    test.PrepareHealth(&load);

    static const int aChoices[] = { 0, 39, 49, 38, 48, 46 };
    static const char* aEnglish[] = {
        "Healing: Automatic",
        "Healing: Small herbs",
        "Healing: Small health pack",
        "Healing: Big herbs",
        "Healing: Big health pack",
        "Healing: Poison kit",
    };
    static const char* aGerman[] = {
        "Heilung: Automatisch",
        "Heilung: Kleine Kr\xC3\xA4uter",
        "Heilung: Kleines Medipack",
        "Heilung: Gro\xC3\x9F" "e Kr\xC3\xA4uter",
        "Heilung: Gro\xC3\x9F" "es Medipack",
        "Heilung: Gegengift",
    };

    for ( size_t i = 0; i < STD_ARRAYLEN(aChoices); ++i )
    {
        sithHealthChoice_Restore(aChoices[i]);
        if ( aChoices[i] != 0 )
        {
            test.SetHealthCarried(aChoices[i], true);
        }
        JonesUiText_SetLanguage(JonesUiLanguage::English);
        CHECK(test.DescribeHealth().text == aEnglish[i]);
        JonesUiText_SetLanguage(JonesUiLanguage::German);
        CHECK(test.DescribeHealth().text == aGerman[i]);
    }

    // The game's string table wins over the readable fallback name.
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    sithHealthChoice_Restore(49);
    test.SetHealthCarried(49, true);
    JonesUiTest_SetString("JONES_STR_INV_MEDICINE", "M\xF6" "chten");
    CHECK(test.DescribeHealth().text == "Healing: M\xC3\xB6" "chten");
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    CHECK(test.DescribeHealth().text == "Heilung: M\xC3\xB6" "chten");

    JonesUiTest_SetString("JONES_STR_INV_VENOM", "Gift");
    sithHealthChoice_Restore(46);
    test.SetHealthCarried(46, true);
    CHECK(test.DescribeHealth().text == "Heilung: Gift");
    JonesUiTest_SetString(nullptr, nullptr);
    CHECK(test.DescribeHealth().text == "Heilung: Gegengift");
}

TEST_CASE("the healing hint dims a chosen item that is not carried")
{
    HintTest test;
    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
    test.OpenMarked(2, true);
    IconLoad load;
    test.PrepareHealth(&load);
    sithHealthChoice_Restore(49);

    test.SetHealthCarried(49, false);
    JonesWeaponWheelHealthHintLayoutForTest layout = test.DescribeHealth();
    CHECK(layout.bShown);
    CHECK(layout.bDimmed);
    CHECK(layout.text == "Healing: Small health pack");
    CHECK(layout.textColor.a == doctest::Approx(0.35f));

    test.SetHealthCarried(49, true);
    layout = test.DescribeHealth();
    CHECK_FALSE(layout.bDimmed);
    CHECK(layout.text == "Healing: Small health pack");
    CHECK(layout.textColor.a == doctest::Approx(1.0f));

    // The carried test ignores the temporary disabled bit.
    test.SetHealthItem(49, 1.0f,
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE
            | SITHINVENTORY_ITEM_DISABLED));
    layout = test.DescribeHealth();
    CHECK_FALSE(layout.bDimmed);

    // Empty again: still named, dimmed again.
    test.SetHealthCarried(49, false);
    layout = test.DescribeHealth();
    CHECK(layout.bDimmed);
    CHECK(layout.text == "Healing: Small health pack");

    // Automatic is never dimmed, even with no health items.
    sithHealthChoice_Restore(0);
    layout = test.DescribeHealth();
    CHECK_FALSE(layout.bDimmed);
    CHECK(layout.text == "Healing: Automatic");
}

TEST_CASE("the healing hint fits below the slot hint at every resolution and language")
{
    HintTest test;
    test.DefaultScheme();
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenMarked(2, true);

    static const int aChoices[] = { 0, 39, 49, 38, 48, 46 };
    const struct
    {
        float canvasWidth;
        float pixelScale;
    } aResolutions[] = {
        { 640.0f, 1.0f },
        { 1920.0f / (1080.0f / 480.0f), 1080.0f / 480.0f },
        { 2560.0f / (1440.0f / 480.0f), 1440.0f / 480.0f },
    };

    for ( size_t r = 0; r < STD_ARRAYLEN(aResolutions); ++r )
    {
        for ( int language = 0; language < 2; ++language )
        {
            JonesUiText_SetLanguage(language == 0
                ? JonesUiLanguage::English : JonesUiLanguage::German);
            for ( size_t i = 0; i < STD_ARRAYLEN(aChoices); ++i )
            {
                sithHealthChoice_Restore(aChoices[i]);
                if ( aChoices[i] != 0 )
                {
                    test.SetHealthCarried(aChoices[i], true);
                }
                IconLoad load;
                test.Prepare(&load, aResolutions[r].pixelScale);
                test.PrepareHealth(&load, aResolutions[r].pixelScale);

                const JonesWeaponWheelHealthHintLayoutForTest health =
                    test.DescribeHealth(aResolutions[r].canvasWidth);
                const JonesWeaponWheelSlotsHintLayoutForTest first =
                    test.Describe(aResolutions[r].canvasWidth);
                REQUIRE(health.bShown);
                REQUIRE(first.bShown);
                CHECK(health.backdrop.x >= 0.0f);
                CHECK(health.backdrop.x + health.backdrop.width
                    <= aResolutions[r].canvasWidth);
                CHECK(health.backdrop.y == doctest::Approx(
                    first.backdrop.y + first.backdrop.height));
                CHECK(health.backdrop.y > JonesWeaponWheelLayout::kCenterY
                    + JonesWeaponWheelLayout::kOuterRadius);
                CHECK(health.backdrop.y + health.backdrop.height <= 480.0f);
                CHECK(health.textRect.x >= health.backdrop.x);
                CHECK(health.textRect.x + health.textRect.width
                    <= health.backdrop.x + health.backdrop.width);
                CHECK(health.iconRect.x + health.iconRect.width <= health.textRect.x);
            }
        }
    }
}

TEST_CASE("the healing hint chooses the next frame and draws without loading")
{
    HintTest test;
    test.EmptyScheme();
    test.Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
    test.OpenMarked(2, true);
    sithHealthChoice_Restore(0);
    test.SetHealthCarried(49, true);

    IconLoad load;
    test.PrepareHealth(&load);
    CHECK(load.calls == 1);
    CHECK(test.DescribeHealth().text == "Healing: Automatic");

    JonesHudWidgetFrame frame = test.Frame(&load);
    JonesWeaponWheelHealthHint_Draw(frame, 1.0f);
    CHECK(load.calls == 1);

    // The choice changes show on the next frame, with no extra loading in Draw.
    sithHealthChoice_Restore(49);
    test.PrepareHealth(&load);
    CHECK(load.calls == 2);
    CHECK(test.DescribeHealth().text == "Healing: Small health pack");
    JonesWeaponWheelHealthHint_Draw(frame, 1.0f);
    CHECK(load.calls == 2);
}
