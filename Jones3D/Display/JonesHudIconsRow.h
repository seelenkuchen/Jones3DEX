// Added: the item icon maker's carried row-item bookkeeping. It owns the extra icons made for
// the inventory row items beyond the fixed HUD item set, keyed by menu id so several menu items
// sharing one inventory id keep separate pictures.
#ifndef JONES3D_DISPLAY_JONESHUDICONSROW_H
#define JONES3D_DISPLAY_JONESHUDICONSROW_H
#include <j3dcore/j3d.h>
#include <Jones3D/Display/JonesHudIconImage.h>
#include <Jones3D/Display/JonesItemRow.h>
#include <stdbool.h>
#include <stddef.h>

// Added: room for the carried row items and the one always-requested treasure chest picture.
#define JONESHUDICONSROW_MAX_ENTRIES (JONESITEMROW_MAX_ITEMS + 1)

J3D_EXTERN_C_START

typedef struct sJonesHudIconsRowEntry
{
    int               menuId;
    int               inventoryId;
    JonesHudIconImage image;
    bool              bOmitted; // no model or no pixels; not retried for this carried set
} JonesHudIconsRowEntry;

typedef struct sJonesHudIconsRowSet
{
    JonesHudIconsRowEntry aEntries[JONESHUDICONSROW_MAX_ENTRIES];
    size_t                numEntries;
} JonesHudIconsRowSet;

// Added: frees every row icon and empties the set. Safe on a zeroed set and twice.
void JonesHudIconsRow_Clear(JonesHudIconsRowSet* pSet);

// Added: matches the set to the carried row items, keeping the images of items still carried,
// adding new entries as pending and freeing the images of items no longer carried. Returns true
// when a finished image was removed.
bool JonesHudIconsRow_Sync(JonesHudIconsRowSet* pSet,
    const JonesItemRowItem* aCarried, size_t numCarried);

// Added: the indices of the first pending entries, at most maxIndices, in carried order.
size_t JonesHudIconsRow_SelectPending(const JonesHudIconsRowSet* pSet,
    size_t* pOutIndices, size_t maxIndices);

// Added: mutable access to an entry, or NULL out of range.
JonesHudIconsRowEntry* JonesHudIconsRow_Get(JonesHudIconsRowSet* pSet, size_t index);

// Added: transfers pImage into the entry and clears pImage. The entry is no longer omitted.
void JonesHudIconsRow_SetImage(JonesHudIconsRowSet* pSet, size_t index,
    JonesHudIconImage* pImage);

// Added: marks an entry as permanently left out for this carried set.
void JonesHudIconsRow_MarkOmitted(JonesHudIconsRowSet* pSet, size_t index);

// Added: the finished image of the row item with this menu id or inventory id, or NULL. The
// menu-id lookup disambiguates several menu items that share one inventory id.
const JonesHudIconImage* JonesHudIconsRow_GetImageByMenu(const JonesHudIconsRowSet* pSet,
    int menuId);
const JonesHudIconImage* JonesHudIconsRow_GetImageByInventory(const JonesHudIconsRowSet* pSet,
    int inventoryId);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESHUDICONSROW_H
