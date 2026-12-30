// Added: the Babylon platform's new inventory row input reader: wheel notches and their sign,
// press edges, pointer position on the 480-high canvas, keyboard keys and the Activate binding,
// gamepad stick and buttons, and freeing and recapturing the pointer.
#include <doctest.h>

#include <Jones3D/Display/JonesItemRowDeviceInput.h>
#include <Jones3D/Main/JonesMainSys.h>
#include <Jones3D/Platform/Babylon/JonesKeyboardControl.h>

#include <sith/Devices/sithControl.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>
#include <std/Babylon/stdBabylonMouseCapture.h>
#include <std/General/stdKeys.h>
#include <std/General/stdPlatform.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/NullPlatform.h>
#include <babylon/platform/Window.h>
#include <babylon/time/NullClock.h>

#include <cstddef>
#include <memory>

namespace
{
    babylon::input::InputState g_input;
    bool g_bActive = true;

    struct Context
    {
        babylon::time::NullClock clock;
        babylon::time::NullClock virtualClock;
        babylon::platform::NullPlatform platform;
        std::unique_ptr<babylon::platform::Window> pWindow;
        StdBabylonContext context{};

        Context()
        {
            g_bActive = true;
            babylon::platform::WindowDesc desc;
            desc.title = "row input test";
            desc.size = babylon::platform::Size{ 960, 540 };
            pWindow = platform.createWindow(desc);
            context.pClock        = &clock;
            context.pVirtualClock = &virtualClock;
            context.pPlatform     = &platform;
            context.pWindow       = pWindow.get();
            stdBabylon_SetContext(&context);
        }

        ~Context()
        {
            stdBabylon_SetContext(nullptr);
        }
    };
}

std::size_t stdBabylonEvents_Pump()
{
    return 0;
}

babylon::input::InputState& stdBabylonEvents_InputState()
{
    return g_input;
}

bool JonesMain_IsAppActive(void)
{
    return g_bActive;
}

namespace
{
    void ApplyMouse(const float x, const float y, const float dx, const float dy)
    {
        g_input.apply(babylon::platform::MouseMoved{ 0u, x, y, dx, dy });
    }

    void ApplyWheel(const float dy)
    {
        g_input.apply(babylon::platform::MouseWheelMoved{ 0u, 0.0f, dy });
    }

    void ApplyWheelX(const float dx)
    {
        g_input.apply(babylon::platform::MouseWheelMoved{ 0u, dx, 0.0f });
    }

    void ApplyKey(const babylon::platform::Key key, const bool down)
    {
        g_input.apply(babylon::platform::KeyChanged{ 0u, key, down, false });
    }

    void ApplyButton(const babylon::platform::MouseButton button, const bool down)
    {
        g_input.apply(babylon::platform::MouseButtonChanged{ 0u, button, down });
    }
}

TEST_CASE("row input reports the canvas pointer, mouse edges and whole wheel notches")
{
    Context context;
    g_input = babylon::input::InputState{};
    JonesItemRowDeviceInput_Reset();

    JonesItemRowDeviceInput input{};
    ApplyMouse(480.0f, 270.0f, 0.0f, 0.0f);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.canvasHeight == doctest::Approx(480.0f));
    CHECK(input.canvasWidth == doctest::Approx(480.0f * 960.0f / 540.0f));
    CHECK(input.pointerX == doctest::Approx(480.0f * 480.0f / 540.0f));
    CHECK(input.pointerY == doctest::Approx(270.0f * 480.0f / 540.0f));
    CHECK(input.bFocused);
    CHECK_FALSE(input.bMouseLeftPressed);
    CHECK_FALSE(input.bMouseRightPressed);

    ApplyButton(babylon::platform::MouseButton::Left, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bMouseLeftPressed);
    JonesItemRowDeviceInput_Read(&input);
    CHECK_FALSE(input.bMouseLeftPressed); // held, not a new press
    ApplyButton(babylon::platform::MouseButton::Left, false);
    JonesItemRowDeviceInput_Read(&input);
    CHECK_FALSE(input.bMouseLeftPressed);
    ApplyButton(babylon::platform::MouseButton::Left, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bMouseLeftPressed);
    ApplyButton(babylon::platform::MouseButton::Left, false);
    JonesItemRowDeviceInput_Read(&input);

    ApplyButton(babylon::platform::MouseButton::Right, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bMouseRightPressed);
    JonesItemRowDeviceInput_Read(&input);
    CHECK_FALSE(input.bMouseRightPressed);
    ApplyButton(babylon::platform::MouseButton::Right, false);
    JonesItemRowDeviceInput_Read(&input);

    // A wheel notch down (negative dy) is next; up is previous; fractions stay.
    JonesItemRowDeviceInput_Reset();
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.wheelSteps == 0);
    ApplyWheel(-0.4f);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.wheelSteps == 0);
    ApplyWheel(-0.4f);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.wheelSteps == 0);
    ApplyWheel(-0.2f);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.wheelSteps == 1);
    ApplyWheel(0.5f);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.wheelSteps == 0);
    ApplyWheel(0.6f);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.wheelSteps == -1);

    ApplyWheel(-2.0f);
    JonesItemRowDeviceInput_Reset();
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.wheelSteps == 0);

    // A horizontal wheel notch to the right is next too.
    ApplyWheelX(1.0f);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.wheelSteps == 1);
    ApplyWheelX(-1.0f);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.wheelSteps == -1);
}

TEST_CASE("row input reads the keyboard, the Activate binding and the gamepad")
{
    Context context;
    g_input = babylon::input::InputState{};
    sithControl_ResetGlobals();
    sithControl_RegisterKeyFunction(SITHCONTROL_ACTIVATE);
    sithControl_BindControl(SITHCONTROL_ACTIVATE, STDKEY_J, (SithControlBindFlag)0);
    JonesItemRowDeviceInput_Reset();

    JonesItemRowDeviceInput input{};
    JonesItemRowDeviceInput_Read(&input);
    CHECK_FALSE(input.bKeyLeft);
    CHECK_FALSE(input.bKeyRight);
    CHECK_FALSE(input.bKeyUse);
    CHECK_FALSE(input.bKeyEscape);

    ApplyKey(babylon::platform::Key::Left, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bKeyLeft);
    CHECK_FALSE(input.bKeyRight);
    ApplyKey(babylon::platform::Key::Left, false);
    ApplyKey(babylon::platform::Key::A, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bKeyLeft);
    ApplyKey(babylon::platform::Key::A, false);
    ApplyKey(babylon::platform::Key::D, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bKeyRight);
    ApplyKey(babylon::platform::Key::D, false);
    ApplyKey(babylon::platform::Key::Right, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bKeyRight);
    ApplyKey(babylon::platform::Key::Right, false);

    ApplyKey(babylon::platform::Key::Enter, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bKeyUse);
    ApplyKey(babylon::platform::Key::Enter, false);
    ApplyKey(babylon::platform::Key::KeypadEnter, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bKeyUse);
    ApplyKey(babylon::platform::Key::KeypadEnter, false);
    ApplyKey(babylon::platform::Key::J, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bKeyUse);
    ApplyKey(babylon::platform::Key::J, false);
    ApplyKey(babylon::platform::Key::Escape, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bKeyEscape);
    ApplyKey(babylon::platform::Key::Escape, false);

    g_input.apply(babylon::platform::GamepadConnected{ 7u, babylon::platform::GamepadType::Unknown });
    g_input.apply(babylon::platform::GamepadAxisMoved{
        7u, babylon::platform::GamepadAxis::LeftX, 0.75f });
    g_input.apply(babylon::platform::GamepadAxisMoved{
        7u, babylon::platform::GamepadAxis::LeftY, -0.6f });
    g_input.apply(babylon::platform::GamepadButtonChanged{
        7u, babylon::platform::GamepadButton::DpadRight, true });
    g_input.apply(babylon::platform::GamepadButtonChanged{
        7u, babylon::platform::GamepadButton::DpadLeft, true });
    g_input.apply(babylon::platform::GamepadButtonChanged{
        7u, babylon::platform::GamepadButton::DpadUp, true });
    g_input.apply(babylon::platform::GamepadButtonChanged{
        7u, babylon::platform::GamepadButton::DpadDown, true });
    g_input.apply(babylon::platform::GamepadButtonChanged{
        7u, babylon::platform::GamepadButton::South, true });
    g_input.apply(babylon::platform::GamepadButtonChanged{
        7u, babylon::platform::GamepadButton::East, true });
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.stickX == doctest::Approx(0.75f));
    CHECK(input.stickY == doctest::Approx(-0.6f));
    CHECK(input.bDpadRight);
    CHECK(input.bDpadLeft);
    CHECK(input.bDpadUp);
    CHECK(input.bDpadDown);
    CHECK(input.bPadA);
    CHECK(input.bPadB);

    sithControl_ResetGlobals();
}

TEST_CASE("row input treats held mouse buttons as the reset and focus-return baseline")
{
    Context context;
    g_input = babylon::input::InputState{};

    // A button held when the reset runs does not report a press until it is released and pressed again.
    ApplyButton(babylon::platform::MouseButton::Left, true);
    ApplyButton(babylon::platform::MouseButton::Right, true);
    JonesItemRowDeviceInput_Reset();

    JonesItemRowDeviceInput input{};
    JonesItemRowDeviceInput_Read(&input);
    CHECK_FALSE(input.bMouseLeftPressed);
    CHECK_FALSE(input.bMouseRightPressed);
    JonesItemRowDeviceInput_Read(&input);
    CHECK_FALSE(input.bMouseLeftPressed);
    CHECK_FALSE(input.bMouseRightPressed);

    ApplyButton(babylon::platform::MouseButton::Left, false);
    ApplyButton(babylon::platform::MouseButton::Right, false);
    JonesItemRowDeviceInput_Read(&input);
    CHECK_FALSE(input.bMouseLeftPressed);
    CHECK_FALSE(input.bMouseRightPressed);
    ApplyButton(babylon::platform::MouseButton::Left, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bMouseLeftPressed);
    ApplyButton(babylon::platform::MouseButton::Left, false);
    JonesItemRowDeviceInput_Read(&input);
    ApplyButton(babylon::platform::MouseButton::Right, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bMouseRightPressed);

    // Buttons held when the focus returns wait for release too.
    JonesItemRowDeviceInput_Reset();
    JonesItemRowDeviceInput_Read(&input);
    g_bActive = false;
    JonesItemRowDeviceInput_Read(&input);
    CHECK_FALSE(input.bFocused);
    ApplyButton(babylon::platform::MouseButton::Left, false);
    ApplyButton(babylon::platform::MouseButton::Left, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK_FALSE(input.bFocused);
    g_bActive = true;
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bFocused);
    CHECK_FALSE(input.bMouseLeftPressed);
    ApplyButton(babylon::platform::MouseButton::Left, false);
    JonesItemRowDeviceInput_Read(&input);
    CHECK_FALSE(input.bMouseLeftPressed);
    ApplyButton(babylon::platform::MouseButton::Left, true);
    JonesItemRowDeviceInput_Read(&input);
    CHECK(input.bMouseLeftPressed);
}

TEST_CASE("row input frees the pointer while open and captures it again afterwards")
{
    Context context;
    g_input = babylon::input::InputState{};
    JonesItemRowDeviceInput_Reset();

    // Enter gameplay capture first, as a controls read does.
    CHECK(stdBabylonMouseCapture_ControlsRead(true));
    CHECK(context.pWindow->relativeMouse());

    JonesItemRowDeviceInput_SetPointerFree(true);
    CHECK_FALSE(context.pWindow->relativeMouse());

    JonesItemRowDeviceInput_SetPointerFree(false);
    stdBabylonMouseCapture_ControlsRead(true);
    CHECK(context.pWindow->relativeMouse());

    // A reset restores the pointer too.
    JonesItemRowDeviceInput_SetPointerFree(true);
    CHECK_FALSE(context.pWindow->relativeMouse());
    JonesItemRowDeviceInput_Reset();
    stdBabylonMouseCapture_ControlsRead(true);
    CHECK(context.pWindow->relativeMouse());
}
