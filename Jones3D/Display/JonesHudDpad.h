// Added: the D-pad display's state shared by the game HUD and the Babylon present overlay. The
// game HUD takes one snapshot per frame of what the quick buttons do and what Indy carries; the
// overlay draws it from that snapshot. Presentation only: it never reaches the simulation or a
// savegame.
#ifndef JONES3D_DISPLAY_JONESHUD_DPAD_H
#define JONES3D_DISPLAY_JONESHUD_DPAD_H
#include <j3dcore/j3d.h>
#include <stdbool.h>

J3D_EXTERN_C_START

#define JONESHUD_CFG_HUD_DPADDISPLAY "ui.hud.dpadDisplay"

// Added: how the D-pad display behaves. Fade is the Enhanced default; its unused state dims to the
// health indicator's resting alpha instead of vanishing. An unknown config value falls back to
// Fade. Retail and QOL-off builds are locked to Off.
typedef enum eJonesHudDpadMode
{
    JONESHUD_DPADMODE_OFF = 0,
    JONESHUD_DPADMODE_FADE,
    JONESHUD_DPADMODE_ALWAYS,
} JonesHudDpadMode;

// Added: what one slot of the cross shows. inventoryId is the inventory id to draw (0 = nothing);
// assignedInventoryId is the assigned wheel weapon while the weapon wheel's slots are active (even
// when it is not owned and the slot is shown empty, so an assignment change still counts as a
// change); count is the health item's stack count (0 for the other slots); bInHand marks the
// lighter or the weapon in hand; bAvailable is true when the slot is shown at full strength and
// false when it is dimmed. Temporary disabling does not change it.
typedef struct sJonesHudDpadSlot
{
    int assignedInventoryId;
    int inventoryId;
    int count;
    bool bAvailable;
    bool bInHand;
} JonesHudDpadSlot;

// Added: the snapshot of the five slots. The middle is the weapon in hand, the four arms are the
// actions bound to the D-pad directions. Unbound directions are not drawn by the overlay.
typedef struct sJonesHudDpadState
{
    JonesHudDpadSlot lighter;
    JonesHudDpadSlot health;
    JonesHudDpadSlot previousWeapon;
    JonesHudDpadSlot nextWeapon;
    JonesHudDpadSlot weaponInHand;
} JonesHudDpadState;

// Added: reads ui.hud.dpadDisplay and applies it, without writing the key when it is absent. The
// Gameplay Options row calls SetMode on a change, which writes the key.
JonesHudDpadMode JonesHudDpad_LoadConfig(void);
void JonesHudDpad_SetMode(JonesHudDpadMode mode);
JonesHudDpadMode JonesHudDpad_GetMode(void);

// Added: clears the snapshot and fade state for a new level or a loaded save. The mode is kept.
void JonesHudDpad_Reset(void);

// Added: refreshes the snapshot and fade state once per game frame, after the HUD and before the
// present. Does nothing in Off mode. Uses the game clock, so menus and pause stop the fade. It
// stays hidden during cutscenes, with the game's HUD off, in menus or the item popup and in
// vehicles, but not while ordinary moves disable the controls.
void JonesHudDpad_Update(void);

// Added: reports a D-pad press from the overlay. In Fade mode it brings the cross back to full
// strength and holds it as if a snapshot value had changed. Ignored while hidden or Off.
void JonesHudDpad_NotifyPress(void);

// Added: the current fade opacity in 0..1 and the last snapshot. The overlay reads both while it
// draws the cross.
float JonesHudDpad_GetOpacity(void);
const JonesHudDpadState* JonesHudDpad_GetState(void);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESHUD_DPAD_H
