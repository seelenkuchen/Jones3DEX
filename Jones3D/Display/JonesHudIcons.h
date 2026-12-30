#ifndef JONES3D_DISPLAY_JONESHUDICONS_H
#define JONES3D_DISPLAY_JONESHUDICONS_H
#include <j3dcore/j3d.h>
#include <Jones3D/Display/JonesHudIconImage.h>
#include <std/types.h>

J3D_EXTERN_C_START

// Added: the flat item icons, made once from the HUD's 3D menu item models into the HUD layer and
// kept in memory as cropped premultiplied RGBA8 images. The fixed set covers weapons 1..13 and
// health 38, 39, 46, 48, 49; the carried inventory row items get further 6 x 3 passes on demand
// as their set changes. Nothing is written to disk; the D-pad display draws the finished set as
// light silhouettes. The maker is presentation only: it changes no simulation state.
//
// JonesHudIcons_Request marks that a consumer wants icons; without it JonesHudIcons_Update does
// nothing. The public getter takes the inventory id (not the HUD menu item id); row items with
// several menu entries sharing one inventory id also have JonesHudIcons_GetByMenuId.
// JonesHudIcons_RequestRow marks that the inventory row is shown this frame. JonesHudIcons_Update
// syncs the carried row items and the always-requested treasure chest picture and makes at most
// one further picture pass only when it was called
// since the previous update; without it nothing about row items is collected, freed or made and
// finished row pictures stay until the next sync or an invalidation. The fixed set keeps its own
// timing and is made once before any row pass. An item without a usable model or with an empty
// crop gets no image while the others are kept, with one log line naming the inventory ids left
// out; a failed fixed-set attempt logs once and is not retried until then, while a failed row
// pass omits only its items for the current carried set. JonesHudIcons_GetGeneration changes
// whenever a finished set replaces the last one, a row image is added or removed, or a set is
// dropped, so a consumer knows its textures are stale.
void JonesHudIcons_Request(void);
void JonesHudIcons_RequestRow(void);
void JonesHudIcons_Update(void);
void JonesHudIcons_Invalidate(void);

// The cropped premultiplied RGBA8 image for inventoryId, or NULL before the first set is made,
// after Invalidate, for an id without an icon, or for an item left out of the set without pixels.
// The pointer stays valid until Invalidate, Shutdown or a newer set replaces it.
const JonesHudIconImage* JonesHudIcons_Get(int inventoryId);

// Added: the finished image of the HUD menu item with this menu id, or NULL. It covers the fixed
// menu entries and the carried row items, disambiguating row items that share an inventory id.
const JonesHudIconImage* JonesHudIcons_GetByMenuId(int menuId);

uint32_t JonesHudIcons_GetGeneration(void);

// Drops every icon and all maker state. Safe twice.
void JonesHudIcons_Shutdown(void);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESHUDICONS_H
