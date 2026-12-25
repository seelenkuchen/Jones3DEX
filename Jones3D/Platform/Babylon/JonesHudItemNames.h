// Added: the game string-table key of an inventory item's display name, shared by the D-pad
// display and the weapon wheel.
#ifndef JONES3D_PLATFORM_BABYLON_JONESHUD_ITEMNAMES_H
#define JONES3D_PLATFORM_BABYLON_JONESHUD_ITEMNAMES_H
#ifndef __cplusplus
#error "JonesHudItemNames.h is C++ only: it names the shared HUD item-name table."
#endif

// Returns the JONES_STR_ key for the inventory id, or nullptr when it has no display name.
const char* JonesHudItemNames_GetKey(int inventoryId);

#endif // JONES3D_PLATFORM_BABYLON_JONESHUD_ITEMNAMES_H
