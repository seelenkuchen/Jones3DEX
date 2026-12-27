#ifndef JONES3D_DISPLAY_JONESHUDICONS_H
#define JONES3D_DISPLAY_JONESHUDICONS_H
#include <j3dcore/j3d.h>
#include <Jones3D/Display/JonesHudIconImage.h>
#include <std/types.h>

J3D_EXTERN_C_START

// Added: the flat item icons, made once from the HUD's 3D menu item models into the HUD layer and
// kept in memory as cropped premultiplied RGBA8 images. Nothing is written to disk; the D-pad
// display draws the finished set as light silhouettes. The maker is presentation only: it changes
// no simulation state.
//
// JonesHudIcons_Request marks that a consumer wants icons; without it JonesHudIcons_Update does
// nothing. The public getter takes the inventory id (not the HUD menu item id):
//   weapons 1..13, health 38, 39, 46, 48, 49.
// JonesHudIcons_Update is called before the gameplay frame; once a valid set exists it does
// nothing until Invalidate drops it. An item without a usable model or with an empty crop gets no
// image while the others are kept, with one log line naming the inventory ids left out; the set
// fails only when no item gave an image or the frame read failed, and a failed attempt logs once
// and is not retried until then. JonesHudIcons_GetGeneration changes whenever a finished set
// replaces the last one or a set is dropped, so a consumer knows its textures are stale.
void JonesHudIcons_Request(void);
void JonesHudIcons_Update(void);
void JonesHudIcons_Invalidate(void);

// The cropped premultiplied RGBA8 image for inventoryId, or NULL before the first set is made,
// after Invalidate, for an id without an icon, or for an item left out of the set without pixels.
// The pointer stays valid until Invalidate, Shutdown or a newer set replaces it.
const JonesHudIconImage* JonesHudIcons_Get(int inventoryId);

uint32_t JonesHudIcons_GetGeneration(void);

// Drops every icon and all maker state. Safe twice.
void JonesHudIcons_Shutdown(void);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESHUDICONS_H
