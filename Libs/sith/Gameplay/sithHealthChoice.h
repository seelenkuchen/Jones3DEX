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

// Added: makes the choice automatic (0) and drops any use request. Leaves the active flag as it
// is.
void sithHealthChoice_Reset(void);

// Added: sets the choice; an invalid id becomes automatic (0). The choice is saved in the HEAL
// block; only the use request and the active flag are not saved.
void sithHealthChoice_Set(int itemId);

// Added: the choice only counts while active. Default inactive; the game layer sets it while
// the wheel's pad part is active. Setting it false drops any use request. Not saved.
void sithHealthChoice_SetActive(bool bActive);
bool sithHealthChoice_IsActive(void);

// Added: a one-shot request to use itemId on the next simulation tick. Ignored while the choice
// is inactive or the id is invalid. Not saved.
void sithHealthChoice_RequestUse(int itemId);

// Added: returns the requested item id and clears the request, or 0 when there is none.
int sithHealthChoice_TakeUseRequest(void);

J3D_EXTERN_C_END
#endif // SITH_SITHHEALTHCHOICE_H
