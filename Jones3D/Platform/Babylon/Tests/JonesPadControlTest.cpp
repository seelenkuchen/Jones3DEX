// Added: the shared pad-control query used by the weapon wheel and assigned-slots readers. It
// drives a real InputState through its button, D-pad and axis events and binds the controls with
// sithControl, so the checks and thresholds match the game's joystick bindings.
#include <doctest.h>

#include <Jones3D/Platform/Babylon/JonesPadControl.h>

#include <sith/Devices/sithControl.h>

#include <std/General/stdControl.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>

#include <cstddef>

namespace
{
    using namespace babylon;

    constexpr platform::GamepadId kPad = 1u;

    struct PadControlTest
    {
        input::InputState input;

        PadControlTest()
        {
            sithControl_ResetGlobals();
            stdControl_Reset();
            sithControl_RegisterKeyFunction(SITHCONTROL_WEAPONTOGGLE);
            sithControl_RegisterKeyFunction(SITHCONTROL_JUMP);
            sithControl_RegisterKeyFunction(SITHCONTROL_MAP);
            input.apply(platform::GamepadConnected{ kPad, platform::GamepadType::Xbox });
        }

        ~PadControlTest()
        {
            sithControl_ResetGlobals();
            stdControl_Reset();
        }

        void BindButton(SithControlFunction keyId, std::size_t buttonIndex)
        {
            sithControl_BindControl(keyId, STDCONTROL_JOYSTICK_GETBUTTON(0, buttonIndex),
                (SithControlBindFlag)0);
        }

        void BindPov(SithControlFunction keyId, std::size_t direction)
        {
            sithControl_BindControl(keyId, STDCONTROL_JOYSTICK_GETPOV(0, 0, direction),
                (SithControlBindFlag)0);
        }

        void BindAxis(SithControlFunction keyId, std::size_t aid, std::size_t polarity)
        {
            stdControl_RegisterAxis(aid, -32768, 32767, 0.0f);
            REQUIRE(sithControl_BindAxis(keyId, aid | polarity,
                (SithControlBindFlag)0) != nullptr);
        }

        void Button(platform::GamepadButton button, bool down)
        {
            input.apply(platform::GamepadButtonChanged{ kPad, button, down });
        }

        void Axis(platform::GamepadAxis axis, float value)
        {
            input.apply(platform::GamepadAxisMoved{ kPad, axis, value });
        }

        bool Held(SithControlFunction keyId)
        {
            return JonesPadControl_IsHeld(input, kPad, 0u, keyId);
        }
    };
}

TEST_CASE("pad control finds a bound button and ignores other buttons and controls")
{
    PadControlTest test;
    test.BindButton(SITHCONTROL_WEAPONTOGGLE, 0u); // South

    CHECK_FALSE(test.Held(SITHCONTROL_WEAPONTOGGLE));
    test.Button(platform::GamepadButton::East, true);
    CHECK_FALSE(test.Held(SITHCONTROL_WEAPONTOGGLE));
    CHECK_FALSE(test.Held(SITHCONTROL_MAP));
    test.Button(platform::GamepadButton::East, false);

    test.Button(platform::GamepadButton::South, true);
    CHECK(test.Held(SITHCONTROL_WEAPONTOGGLE));
    CHECK_FALSE(test.Held(SITHCONTROL_MAP)); // a registered but unbound control
    test.Button(platform::GamepadButton::South, false);
    CHECK_FALSE(test.Held(SITHCONTROL_WEAPONTOGGLE));
}

TEST_CASE("pad control finds a bound D-pad direction")
{
    PadControlTest test;
    test.BindPov(SITHCONTROL_WEAPONTOGGLE, STDCONTROL_JOYSTICK_POVDIRLEFT);

    test.Button(platform::GamepadButton::DpadUp, true);
    CHECK_FALSE(test.Held(SITHCONTROL_WEAPONTOGGLE));
    test.Button(platform::GamepadButton::DpadUp, false);

    test.Button(platform::GamepadButton::DpadLeft, true);
    CHECK(test.Held(SITHCONTROL_WEAPONTOGGLE));
    test.Button(platform::GamepadButton::DpadLeft, false);
    CHECK_FALSE(test.Held(SITHCONTROL_WEAPONTOGGLE));
}

TEST_CASE("pad control checks both signs of an axis below and above the threshold")
{
    PadControlTest test;
    const std::size_t aid = STDCONTROL_GET_JOYSTICK_AXIS_RX(0u);
    test.BindAxis(SITHCONTROL_WEAPONTOGGLE, aid, STDCONTROL_AID_POSITIVE_AXIS);
    test.BindAxis(SITHCONTROL_JUMP, aid, STDCONTROL_AID_NEGATIVE_AXIS);

    // Below the dead zone plus 0.25 threshold.
    test.Axis(platform::GamepadAxis::RightX, 0.4f);
    CHECK_FALSE(test.Held(SITHCONTROL_WEAPONTOGGLE));
    CHECK_FALSE(test.Held(SITHCONTROL_JUMP));

    // Positive past the threshold only matches the positive binding.
    test.Axis(platform::GamepadAxis::RightX, 0.6f);
    CHECK(test.Held(SITHCONTROL_WEAPONTOGGLE));
    CHECK_FALSE(test.Held(SITHCONTROL_JUMP));

    test.Axis(platform::GamepadAxis::RightX, -0.4f);
    CHECK_FALSE(test.Held(SITHCONTROL_WEAPONTOGGLE));
    CHECK_FALSE(test.Held(SITHCONTROL_JUMP));

    // Negative past the threshold only matches the negative binding.
    test.Axis(platform::GamepadAxis::RightX, -0.6f);
    CHECK_FALSE(test.Held(SITHCONTROL_WEAPONTOGGLE));
    CHECK(test.Held(SITHCONTROL_JUMP));

    test.Axis(platform::GamepadAxis::RightX, 0.0f);
    CHECK_FALSE(test.Held(SITHCONTROL_WEAPONTOGGLE));
    CHECK_FALSE(test.Held(SITHCONTROL_JUMP));
}
