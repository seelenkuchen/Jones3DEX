// Added: the pure state of the new inventory's item row. It keeps only the carried row items,
// the selected index and one update's result; it knows nothing of input devices, drawing or the
// game's inventory. The items are supplied by JonesItemRowGame.
#ifndef JONES3D_DISPLAY_JONESITEMROW_H
#define JONES3D_DISPLAY_JONESITEMROW_H
#include <j3dcore/j3d.h>
#include <Jones3D/types.h>
#include <stdbool.h>

J3D_EXTERN_C_START

// Added: every HUD menu item in the original inventory items column, from the lighter to the
// bonus map.
#define JONESITEMROW_MAX_ITEMS (JONESHUD_MENU_INVITEM_BONUSMAP - JONESHUD_MENU_INVITEM_ZIPPO + 1)

// Added: one item shown in the row. inventoryId is the sith inventory type; pNameKey is the
// JONES_STR_ key of the original menu; count is the number to draw after the name, 0 for none
// (same rule as JonesHud_RenderMenuItem); bBlocked covers the temporary disabled bit and an
// unavailable item; bIsWeaponItem is the hand-held menu item test; bInHand is true when the
// item is the weapon id Indy holds in hand.
typedef struct sJonesItemRowItem
{
    int         menuId;
    int         inventoryId;
    const char* pNameKey;
    int         count;
    bool        bBlocked;
    bool        bIsWeaponItem;
    bool        bInHand;
} JonesItemRowItem;

typedef struct sJonesItemRow
{
    JonesItemRowItem aItems[JONESITEMROW_MAX_ITEMS];
    int              numItems;
    int              selectedIndex;
} JonesItemRow;

// Added: one rendered frame's row input. steps is signed; a positive value moves toward the last
// item and a negative one toward the first. clickedIndex is -1 for no click. bUse activates the
// selected item and bClose closes the row.
typedef struct sJonesItemRowInput
{
    int  steps;
    int  clickedIndex;
    bool bUse;
    bool bClose;
} JonesItemRowInput;

typedef enum eJonesItemRowResult
{
    JONESITEMROW_RESULT_NONE = 0,
    JONESITEMROW_RESULT_MOVED,
    JONESITEMROW_RESULT_USE,
    JONESITEMROW_RESULT_REFUSED,
    JONESITEMROW_RESULT_CLOSE,
} JonesItemRowResult;

typedef struct sJonesItemRowOutput
{
    JonesItemRowResult result;
    int                index; // MOVED, USE and REFUSED: the selected item index; otherwise -1
} JonesItemRowOutput;

// Added: empties the list and clears the selection.
void JonesItemRow_Clear(JonesItemRow* pRow);

// Added: advances one rendered frame and returns the single result. Close wins over the other
// inputs; a click on another valid item selects it, a click on the selected item uses it; a use
// or click on a blocked item is refused and leaves the row unchanged and open. A bUse uses the
// selected item. steps stops at both ends and never wraps; a move that changes nothing is NONE.
// An out-of-range click is ignored. An empty row stays open and gives NONE for every input except
// bClose, which gives CLOSE. A NULL row does nothing; pOutput may be NULL.
JonesItemRowResult JonesItemRow_Update(JonesItemRow* pRow,
    const JonesItemRowInput* pInput, JonesItemRowOutput* pOutput);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESITEMROW_H
