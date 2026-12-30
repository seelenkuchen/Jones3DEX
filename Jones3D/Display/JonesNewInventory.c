// Added: the new inventory row's configuration and opening decision; see JonesNewInventory.h.
#include "JonesNewInventory.h"

#include <std/General/stdConfig.h>

static bool JonesNewInventory_bEnabled = J3D_QOL_VALUE(true, false);

void JonesNewInventory_LoadConfig(void)
{
#ifdef J3D_QOL_IMPROVEMENTS
    if ( stdConfig_HasStarted() )
    {
        JonesNewInventory_bEnabled = stdConfig_GetBool(
            JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY, true);
    }
    else
    {
        JonesNewInventory_bEnabled = true;
    }
#else
    JonesNewInventory_bEnabled = false;
#endif
}

bool JonesNewInventory_IsEnabled(void)
{
    return JonesNewInventory_bEnabled;
}

void JonesNewInventory_SetEnabled(bool bEnabled)
{
#ifdef J3D_QOL_IMPROVEMENTS
    if ( bEnabled == JonesNewInventory_bEnabled )
    {
        return;
    }

    JonesNewInventory_bEnabled = bEnabled;
    if ( stdConfig_HasStarted() )
    {
        (void)stdConfig_SetBool(JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY, bEnabled);
    }
#else
    J3D_UNUSED(bEnabled);
    JonesNewInventory_bEnabled = false;
#endif
}

bool JonesNewInventory_ShouldUse(bool bEnabled, bool bWeaponWheelEnabled,
    bool bFixedTickEnabled, JonesNewInventoryDevice opener,
    bool bModernKeyboardStyle, bool bModernGamepadStyle)
{
    if ( !bEnabled || !bWeaponWheelEnabled || !bFixedTickEnabled )
    {
        return false;
    }

    if ( opener == JONESNEWINVENTORY_DEVICE_KEYBOARD )
    {
        return bModernKeyboardStyle;
    }

    if ( opener == JONESNEWINVENTORY_DEVICE_GAMEPAD )
    {
        return bModernGamepadStyle;
    }

    return false;
}
