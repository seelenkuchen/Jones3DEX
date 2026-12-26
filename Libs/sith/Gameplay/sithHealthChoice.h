// Added: the weapon wheel's healing item choice. Pure state in sith so the save game can store
// it; the game layer decides when the choice is active. It knows nothing of pads or the wheel.
#ifndef SITH_SITHHEALTHCHOICE_H
#define SITH_SITHHEALTHCHOICE_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: the number of healing items, in the wheel heal order.
#define SITHHEALTHCHOICE_NUMITEMS 5

// Added: how many leading healing items the automatic order uses (39, 49, 38, 48). The poison
// kit (46) is only used when chosen and is never part of the automatic order.
#define SITHHEALTHCHOICE_NUMAUTOITEMS 4

// Added: the poison kit's inventory id; it clears the poisoned flag, not health.
#define SITHHEALTHCHOICE_POISONKIT 46

// Added: the healing items in wheel heal order: 39 small herbs, 49 small health pack, 38 big
// herbs, 48 big health pack, 46 poison kit. The first SITHHEALTHCHOICE_NUMAUTOITEMS entries are
// also the automatic order.
extern const int sithHealthChoice_aItems[SITHHEALTHCHOICE_NUMITEMS];

// Added: true for one of the five healing item ids. Zero (automatic) is not an item.
bool sithHealthChoice_IsValidItem(int itemId);

// Added: the chosen healing item id, or 0 for automatic.
int sithHealthChoice_Get(void);

// Added: restores the choice from a save; an invalid id becomes automatic (0).
void sithHealthChoice_Restore(int itemId);

// Added: makes the choice automatic (0). Leaves the active flag as it is.
void sithHealthChoice_Reset(void);

// Added: the choice only counts while active. Default inactive; the game layer sets it while
// the wheel's pad part is active. Not saved.
void sithHealthChoice_SetActive(bool bActive);
bool sithHealthChoice_IsActive(void);

// Added: the next choice when stepping: automatic, then the owned items in heal order, then
// automatic again. pabOwned has one flag per sithHealthChoice_aItems entry; NULL means none
// owned. Starts after the current choice's position even when that item is no longer owned.
// Changes no state.
int sithHealthChoice_GetNext(const bool* pabOwned);

// Added: stores sithHealthChoice_GetNext(pabOwned).
void sithHealthChoice_Step(const bool* pabOwned);

J3D_EXTERN_C_END
#endif // SITH_SITHHEALTHCHOICE_H
