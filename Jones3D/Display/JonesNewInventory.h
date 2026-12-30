// Added: the decision whether the new inventory row replaces the original inventory menu. The row
// applies only in the Enhanced profile with the weapon wheel option, the fixed tick, the
// gameplay.newInventory setting and the opening device's Modern style. Decided once when the
// inventory opens; the original menu runs in every other case.
#ifndef JONES3D_DISPLAY_JONESNEWINVENTORY_H
#define JONES3D_DISPLAY_JONESNEWINVENTORY_H
#include <j3dcore/j3d.h>
#include <stdbool.h>

J3D_EXTERN_C_START

#define JONESNEWINVENTORY_CFG_GAMEPLAY_NEWINVENTORY "gameplay.newInventory"

// Added: the device that opened the inventory. Keyboard and gamepad styles are separate, so the
// opener's own style is the one that has to be Modern.
typedef enum eJonesNewInventoryDevice
{
    JONESNEWINVENTORY_DEVICE_NONE = 0,
    JONESNEWINVENTORY_DEVICE_KEYBOARD,
    JONESNEWINVENTORY_DEVICE_GAMEPAD,
} JonesNewInventoryDevice;

// Added: reads gameplay.newInventory once at startup. On by default in Enhanced; Retail and
// QOL-off builds are locked off and a missing key is not written.
void JonesNewInventory_LoadConfig(void);

// Added: the setting for a later Options row. The setter writes the key only on a change once
// stdConfig has started.
bool JonesNewInventory_IsEnabled(void);
void JonesNewInventory_SetEnabled(bool bEnabled);

// Added: the pure decision. The row is used when the setting, the weapon wheel option and the
// fixed tick are on and the device that opened the inventory is keyboard or gamepad with that
// device's Modern style. All other combinations keep the original inventory.
bool JonesNewInventory_ShouldUse(bool bEnabled, bool bWeaponWheelEnabled,
    bool bFixedTickEnabled, JonesNewInventoryDevice opener,
    bool bModernKeyboardStyle, bool bModernGamepadStyle);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESNEWINVENTORY_H
