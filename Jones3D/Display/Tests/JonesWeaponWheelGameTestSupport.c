// Added: the stubs JonesWeaponWheelGame.c needs which are not part of the game state the game
// test drives: the health HUD flag the wheel checks and the stdControl axis hold recorder.
#include <stdbool.h>
#include <stddef.h>

#include <Jones3D/Display/JonesWeaponSlotsGame.h>
#include <Jones3D/Display/JonesWeaponWheel.h>

#include <sith/Devices/sithControl.h>

#include <std/General/stdControl.h>

int jonesCog_g_bShowHealthHUD = 1;

static bool JonesWeaponWheelGameTestSupport_aAxisHeld[STDCONTROL_MAX_AXES];

void stdControl_SetAxisHeld(size_t axisId, bool bHeld)
{
    const size_t aid = STDCONTROL_GETAID(axisId);
    if ( aid < STDCONTROL_MAX_AXES )
    {
        JonesWeaponWheelGameTestSupport_aAxisHeld[aid] = bHeld;
    }
}

bool JonesWeaponWheelGameTest_IsMovementHeld(void)
{
    return JonesWeaponWheelGameTestSupport_aAxisHeld[STDCONTROL_GET_JOYSTICK_AXIS_X(0)]
        && JonesWeaponWheelGameTestSupport_aAxisHeld[STDCONTROL_GET_JOYSTICK_AXIS_Y(0)];
}

void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut)
{
    if ( pOut )
    {
        pOut->bLeftHeld    = false;
        pOut->bRightHeld   = false;
        pOut->bHealthHeld  = false;
        pOut->bLighterHeld = false;
        pOut->bFocused     = true;
    }
}

bool J3DAPI sithControl_IsModernKeyboardStyle(void)
{
    return false;
}

void J3DAPI sithControl_SetDeviceKeyMuted(SithControlFunction keyId,
    SithControlDevice device, bool bMuted)
{
    (void)keyId;
    (void)device;
    (void)bMuted;
}

bool J3DAPI sithControl_IsKeyboardKeyBound(size_t controlId)
{
    (void)controlId;
    return false;
}

void JonesWeaponWheelInput_Reset(void)
{
}
