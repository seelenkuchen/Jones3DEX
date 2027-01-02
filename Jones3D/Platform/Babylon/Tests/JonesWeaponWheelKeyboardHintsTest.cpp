// Added: the keyboard weapon wheel's hint lines: a keyboard-opened wheel shows the right mouse
// button for setting the healing item and the middle mouse button for the page on both pages,
// the pad's assign line is hidden, the pad lines and icons are unchanged, the texts are German,
// and the gameplay Option help names Q and the Health key in both languages.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiGameplaySettings.h>
#include <Jones3D/Platform/Babylon/JonesUiOptionsHelp.h>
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
#include <babylon/ui/Screen.h>
#include <babylon/uirender/RenderPainter.h>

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
    constexpr std::uint32_t kPadLeft  = STDCONTROL_JOYSTICK_GETPOVLEFT(0, 0);
    constexpr std::uint32_t kPadRight = STDCONTROL_JOYSTICK_GETPOVRIGHT(0, 0);

    constexpr const char* kWeaponWheelHelp =
        "Hold draw, or Q for weapons and the Health key for healing items with Modern keyboard "
        "controls. D-pad assigns.";
    constexpr const char* kWeaponWheelHelpGerman =
        "Halte die Waffentaste, oder Q f\xC3\xBCr Waffen und die Gesundheitstaste f\xC3\xBCr "
        "Heilmittel bei moderner Tastatursteuerung. Steuerkreuz weist zu.";
    constexpr const char* kOldWeaponWheelHelp =
        "Hold the draw button, or Q with Modern keyboard controls, to pick a weapon. D-pad left "
        "or right assigns it.";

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

    struct HintsTest
    {
        SettingsTestContext testContext;
        render::NullDevice device;
        std::unique_ptr<uirender::RenderPainter> painter;
        JonesControlsScheme scheme{};
        std::uint32_t nextGamepad = 1u;

        HintsTest()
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
            sithWeaponSlots_Reset();
            sithHealthChoice_Reset();
            sithHealthChoice_SetActive(true);
            std::memset(&scheme, 0, sizeof(scheme));
            Bind(JONESCONTROL_ACTION_HEALTH, kPadSouth);
            Bind(JONESCONTROL_ACTION_HEALTH, STDKEY_H);
            Bind(JONESCONTROL_ACTION_TOGGLELIGHT, kPadEast);
            Bind(JONESCONTROL_ACTION_PREVWEAPON, kPadLeft);
            Bind(JONESCONTROL_ACTION_NEXTWEAPON, kPadRight);
        }

        ~HintsTest()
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

        void OpenWeaponPage(void)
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
            HealthSnapshot() = JonesHealthChoiceSnapshot{};
            HealthSnapshot().pointedPlace = -1;
        }

        void SetHealingPage(bool bPointed, int pointedPlace, bool bCarried, int setItem)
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

        void PrepareBoth(IconLoad* pLoad)
        {
            JonesHudWidgetFrame frame = Frame(pLoad);
            JonesWeaponWheelSlotsHint_Prepare(frame);
            JonesWeaponWheelHealthHint_Prepare(frame);
        }

        JonesWeaponWheelHealthHintLayoutForTest DescribeHealth(void)
        {
            ui::NullPainterDesc desc;
            desc.glyphWidth = 8.0f;
            desc.lineHeight = 16.0f;
            ui::NullPainter uiPainter(desc);
            return JonesWeaponWheelHealthHint_DescribeForTest(uiPainter, 1u, 640.0f);
        }

        JonesWeaponWheelSlotsHintLayoutForTest DescribeSlots(void)
        {
            ui::NullPainterDesc desc;
            desc.glyphWidth = 8.0f;
            desc.lineHeight = 16.0f;
            ui::NullPainter uiPainter(desc);
            return JonesWeaponWheelSlotsHint_DescribeForTest(uiPainter, 1u, 640.0f);
        }
    };
}

TEST_CASE("a keyboard-opened wheel shows the mouse hint lines on both pages")
{
    HintsTest test;
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenWeaponPage();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, true);
    IconLoad load;
    test.PrepareBoth(&load);

    // Weapon page: only "Healing items" with the middle mouse icon, no assign line.
    JonesWeaponWheelHealthHintLayoutForTest layout = test.DescribeHealth();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK(layout.aLines[1].bShown);
    CHECK(layout.aLines[1].bBound);
    CHECK(layout.aLines[1].bHasIcon);
    CHECK(layout.aLines[1].text == "Healing items");
    CHECK(layout.aLines[1].path == "prompts/keyboard/Mouse_Middle_Key_Dark.png");
    CHECK(layout.aLines[1].backdrop.y == doctest::Approx(442.0f));
    const JonesWeaponWheelSlotsHintLayoutForTest slots = test.DescribeSlots();
    CHECK_FALSE(slots.bShown);
    CHECK_FALSE(slots.bLeftBound);
    CHECK_FALSE(slots.bRightBound);

    // Healing page: right mouse sets, middle mouse returns to weapons.
    test.SetHealingPage(true, 1, true, 0);
    IconLoad healingLoad;
    test.PrepareBoth(&healingLoad);
    layout = test.DescribeHealth();
    CHECK(layout.aLines[0].bShown);
    CHECK(layout.aLines[0].text == "Set for quick healing");
    CHECK(layout.aLines[0].path == "prompts/keyboard/Mouse_Right_Key_Dark.png");
    CHECK(layout.aLines[0].backdrop.y == doctest::Approx(422.0f));
    CHECK(layout.aLines[1].bShown);
    CHECK(layout.aLines[1].text == "Weapons");
    CHECK(layout.aLines[1].path == "prompts/keyboard/Mouse_Middle_Key_Dark.png");
    CHECK(layout.aLines[1].backdrop.y == doctest::Approx(442.0f));
    CHECK_FALSE(test.DescribeSlots().bShown);

    // The same mark conditions as the pad: nothing carried hides the set line, the set item
    // offers automatic.
    test.SetHealingPage(true, 1, false, 0);
    layout = test.DescribeHealth();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK(layout.aLines[1].bShown);
    test.SetHealingPage(true, 1, true, sithHealthChoice_aItems[1]);
    layout = test.DescribeHealth();
    CHECK(layout.aLines[0].bShown);
    CHECK(layout.aLines[0].text == "Choose automatically");

    // German texts on both pages.
    test.SetHealingPage(true, 1, true, 0);
    JonesUiText_SetLanguage(JonesUiLanguage::German);
    layout = test.DescribeHealth();
    CHECK(layout.aLines[0].text == "F\xC3\xBCr Schnellheilung festlegen");
    CHECK(layout.aLines[1].text == "Waffen");
    test.SetHealingPage(false, -1, false, 0);
    // A non-healing snapshot keeps the weapon page; use the weapon page state again.
    JonesWeaponWheelGame_Reset();
    test.OpenWeaponPage();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, false);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, true);
    IconLoad germanLoad;
    test.PrepareBoth(&germanLoad);
    layout = test.DescribeHealth();
    CHECK(layout.aLines[1].text == "Heilmittel");
    JonesUiText_SetLanguage(JonesUiLanguage::English);
}

TEST_CASE("pad-opened hint lines and icons stay unchanged")
{
    HintsTest test;
    test.Gamepad(platform::GamepadType::Xbox);
    test.OpenWeaponPage();
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
    JonesWeaponWheelGame_SetKeyboardActiveForTest(true, false);
    IconLoad load;
    test.PrepareBoth(&load);

    const std::string padHealthPath = JonesUiButtonLayout_GetPromptIconPath(kPadSouth,
        JonesUiButtonLayoutDevice::Controller, "xbox");
    const std::string padLighterPath = JonesUiButtonLayout_GetPromptIconPath(kPadEast,
        JonesUiButtonLayoutDevice::Controller, "xbox");
    const std::string padLeftPath = JonesUiButtonLayout_GetPromptIconPath(kPadLeft,
        JonesUiButtonLayoutDevice::Controller, "xbox");
    const std::string padRightPath = JonesUiButtonLayout_GetPromptIconPath(kPadRight,
        JonesUiButtonLayoutDevice::Controller, "xbox");

    JonesWeaponWheelHealthHintLayoutForTest layout = test.DescribeHealth();
    CHECK_FALSE(layout.aLines[0].bShown);
    CHECK(layout.aLines[1].bShown);
    CHECK(layout.aLines[1].text == "Healing items");
    CHECK(layout.aLines[1].path == padHealthPath);
    const JonesWeaponWheelSlotsHintLayoutForTest slots = test.DescribeSlots();
    CHECK(slots.bShown);
    CHECK(slots.prefixText == "Assign using");
    CHECK(slots.leftPath == padLeftPath);
    CHECK(slots.rightPath == padRightPath);

    test.SetHealingPage(true, 1, true, 0);
    IconLoad healingLoad;
    test.PrepareBoth(&healingLoad);
    layout = test.DescribeHealth();
    CHECK(layout.aLines[0].bShown);
    CHECK(layout.aLines[0].text == "Set for quick healing");
    CHECK(layout.aLines[0].path == padHealthPath);
    CHECK(layout.aLines[1].bShown);
    CHECK(layout.aLines[1].text == "Weapons");
    CHECK(layout.aLines[1].path == padLighterPath);
    CHECK_FALSE(test.DescribeSlots().bShown);
}

TEST_CASE("the weapon wheel help names Q and the Health key in both languages")
{
    HintsTest test;

    JonesUiGameplayLayout layout;
    layout.showText = 1;
    layout.showHints = 1;
    layout.rotateMap = 1;
    layout.difficulty = 1;
    layout.defaultRun = 1;
    layout.reticle = 1;
    layout.blood = 1;
    layout.profile = 1;
    layout.interactionPrompts = 1;
    layout.dpadDisplay = 1;
    layout.weaponWheel = 0;
    layout.weaponWheelSlowMotion = 1;
    layout.newInventory = 3;
    layout.quickWhip = 1;
    layout.easierMoves = 1;
    layout.autoGrabLadders = 1;
    layout.keepPushing = 1;
    layout.fasterMoves = 1;
    layout.fireFlash = 1;
    layout.externalMaterials = 1;
    layout.externalKeyframes = 1;
    layout.fixedTick = 1;
    layout.menuLanguage = 1;
    layout.ok = 2;

    ui::Screen screen;
    screen.widgets.resize(4);

    JonesUiText_SetLanguage(JonesUiLanguage::English);
    JonesUiOptionsHelp_Gameplay(screen, layout);
    CHECK(screen.help[layout.weaponWheel] == kWeaponWheelHelp);
    CHECK(screen.help[layout.weaponWheel].find("Q") != std::string::npos);
    CHECK(screen.help[layout.weaponWheel].find("Health key") != std::string::npos);
    CHECK(screen.help[layout.weaponWheel].find("Modern keyboard") != std::string::npos);

    JonesUiText_SetLanguage(JonesUiLanguage::German);
    JonesUiOptionsHelp_Gameplay(screen, layout);
    CHECK(screen.help[layout.weaponWheel] == kWeaponWheelHelpGerman);
    CHECK(screen.help[layout.weaponWheel].find("Halte") != std::string::npos);
    CHECK(screen.help[layout.weaponWheel].find("Gesundheitstaste") != std::string::npos);
    CHECK(JonesUiText_Get(kWeaponWheelHelp) == std::string(kWeaponWheelHelpGerman));
    CHECK(JonesUiText_Get(kOldWeaponWheelHelp) == std::string(kOldWeaponWheelHelp));
    JonesUiText_SetLanguage(JonesUiLanguage::English);
}
