// Added: the Babylon weapon wheel input reader's Q and mouse reporting. The reader drives a real
// InputState through scripted events and simulation ticks (beginFrame), proving that mouse travel
// survives the cleared per-frame delta, is reported once per rendered frame and starts over
// with no movement after a reset.
#include <doctest.h>

#include <Jones3D/Display/JonesWeaponWheel.h>
#include <Jones3D/Main/JonesMainSys.h>
#include <Jones3D/Platform/Babylon/JonesPadControl.h>

#include <sith/Devices/sithControl.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/stdKeys.h>
#include <std/General/stdPlatform.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>

#include <cstddef>

namespace
{
    babylon::input::InputState g_input;

    struct TimeContext
    {
        babylon::time::NullClock clock;
        babylon::time::NullClock virtualClock;
        StdBabylonContext context{};

        TimeContext()
        {
            context.pClock        = &clock;
            context.pVirtualClock = &virtualClock;
            stdBabylon_SetContext(&context);
        }

        ~TimeContext()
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

bool JonesPadControl_IsHeld(const babylon::input::InputState&, babylon::platform::GamepadId,
    std::size_t, SithControlFunction)
{
    return false;
}

bool JonesMain_IsAppActive(void)
{
    return true;
}

namespace
{
    void ApplyMouse(const float dx, const float dy)
    {
        g_input.apply(babylon::platform::MouseMoved{ 0u, 0.0f, 0.0f, dx, dy });
    }

    void ApplyWheel(const float dy)
    {
        g_input.apply(babylon::platform::MouseWheelMoved{ 0u, 0.0f, dy });
    }
}

TEST_CASE("wheel input reports mouse travel once across ticks and drops it on reset")
{
    TimeContext timeContext;
    g_input = babylon::input::InputState{};
    JonesWeaponWheelInput_Reset();

    JonesWeaponWheelInput input{};

    // The first read after a reset reports no movement, whatever is pending.
    ApplyMouse(50.0f, -20.0f);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.mouseDeltaX == 0.0);
    CHECK(input.mouseDeltaY == 0.0);
    CHECK_FALSE(input.bKeyHeld);

    ApplyMouse(80.0f, -40.0f);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.mouseDeltaX == 80.0);
    CHECK(input.mouseDeltaY == 40.0); // event Y is down; the wheel's Y is up

    // A simulation tick calls beginFrame and clears the per-frame delta, not the travel.
    g_input.beginFrame();
    CHECK(g_input.mouseDeltaX() == 0.0f);
    CHECK(g_input.mouseTravelX() == 130.0);
    CHECK(g_input.mouseTravelY() == -60.0);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.mouseDeltaX == 0.0); // the previous movement is not counted twice
    CHECK(input.mouseDeltaY == 0.0);

    // Motion applied before a simulation tick still survives beginFrame to the next render.
    ApplyMouse(20.0f, 5.0f);
    g_input.beginFrame();
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.mouseDeltaX == 20.0);
    CHECK(input.mouseDeltaY == -5.0);

    // Q held is reported from the keyboard and is released again.
    g_input.apply(babylon::platform::KeyChanged{
        0u, babylon::platform::Key::Q, true, false });
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.bKeyHeld);
    g_input.apply(babylon::platform::KeyChanged{
        0u, babylon::platform::Key::Q, false, false });
    JonesWeaponWheelInput_Read(&input);
    CHECK_FALSE(input.bKeyHeld);

    // A reset drops unread motion and starts a fresh baseline.
    ApplyMouse(100.0f, 100.0f);
    JonesWeaponWheelInput_Reset();
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.mouseDeltaX == 0.0);
    CHECK(input.mouseDeltaY == 0.0);
    ApplyMouse(10.0f, 0.0f);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.mouseDeltaX == 10.0);
    CHECK(input.mouseDeltaY == 0.0);

    // Movement in the negative direction is reported too, not mistaken for a reset.
    ApplyMouse(-30.0f, 25.0f);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.mouseDeltaX == -30.0);
    CHECK(input.mouseDeltaY == -25.0);
}

TEST_CASE("wheel input reads a rebound Health key, the right button and whole wheel notches")
{
    TimeContext timeContext;
    g_input = babylon::input::InputState{};
    JonesWeaponWheelInput_Reset();

    sithControl_ResetGlobals();
    sithControl_RegisterKeyFunction(SITHCONTROL_HEALTH);
    sithControl_BindControl(SITHCONTROL_HEALTH, STDKEY_J, (SithControlBindFlag)0);

    JonesWeaponWheelInput input{};
    JonesWeaponWheelInput_Read(&input);
    CHECK_FALSE(input.bHealthKeyHeld);

    // J is now the Health key (not H), and any key bound to HEALTH counts.
    g_input.apply(babylon::platform::KeyChanged{
        0u, babylon::platform::Key::J, true, false });
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.bHealthKeyHeld);
    g_input.apply(babylon::platform::KeyChanged{
        0u, babylon::platform::Key::J, false, false });
    JonesWeaponWheelInput_Read(&input);
    CHECK_FALSE(input.bHealthKeyHeld);

    g_input.apply(babylon::platform::KeyChanged{
        0u, babylon::platform::Key::H, true, false });
    JonesWeaponWheelInput_Read(&input);
    CHECK_FALSE(input.bHealthKeyHeld);
    g_input.apply(babylon::platform::KeyChanged{
        0u, babylon::platform::Key::H, false, false });

    // The right mouse button is the set button.
    g_input.apply(babylon::platform::MouseButtonChanged{
        0u, babylon::platform::MouseButton::Right, true });
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.bSetButtonHeld);
    g_input.apply(babylon::platform::MouseButtonChanged{
        0u, babylon::platform::MouseButton::Right, false });
    JonesWeaponWheelInput_Read(&input);
    CHECK_FALSE(input.bSetButtonHeld);

    // Whole wheel notches are reported once; fractions stay for the next read.
    JonesWeaponWheelInput_Reset();
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.pageSteps == 0);
    ApplyWheel(0.4f);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.pageSteps == 0);
    ApplyWheel(0.4f);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.pageSteps == 0);
    ApplyWheel(0.2f);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.pageSteps == 1);
    ApplyWheel(-0.5f);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.pageSteps == 0);
    ApplyWheel(-0.6f);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.pageSteps == -1);

    // A reset drops the unread notch travel.
    ApplyWheel(2.0f);
    JonesWeaponWheelInput_Reset();
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.pageSteps == 0);
    ApplyWheel(1.0f);
    JonesWeaponWheelInput_Read(&input);
    CHECK(input.pageSteps == 1);

    sithControl_ResetGlobals();
}
