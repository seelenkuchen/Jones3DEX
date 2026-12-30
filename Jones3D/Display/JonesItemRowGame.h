// Added: the new inventory item row's game connection. It collects the carried items-column
// items from the player, fills the row and its header values, and remembers the item used last in
// this session so the row opens on it while it is carried.
#ifndef JONES3D_DISPLAY_JONESITEMROWGAME_H
#define JONES3D_DISPLAY_JONESITEMROWGAME_H
#include <j3dcore/j3d.h>
#include <Jones3D/Display/JonesItemRow.h>
#include <stdbool.h>
#include <stddef.h>

J3D_EXTERN_C_START

// Added: the row's header values. money is the treasure chest inventory type's amount;
// numFoundTreasures is the HUD's found-treasure count; health and maxHealth are the player's.
typedef struct sJonesItemRowHeader
{
    int   money;
    int   numFoundTreasures;
    float health;
    float maxHealth;
} JonesItemRowHeader;

// Added: forgets the item used last, for a new game, a level load and a save load. Called from
// the same HUD reset paths as the weapon wheel's reset.
void JonesItemRowGame_Reset(void);

// Added: copies the carried items-column items into aOut in display order: lighter, chalk,
// Infernal Machine parts 1 to 5, then the remaining menu ids in order. Returns the count, at most
// maxCount. No player gives an empty list. Name keys, counts and state flags are filled too.
size_t JonesItemRowGame_CollectCarried(JonesItemRowItem* aOut, size_t maxCount);

// Added: fills pRow from the player and pHeader with the current values, selecting the item used
// last in this session if it is still carried, else the first. With no player the row is empty
// and the header is zero. Either pointer may be NULL.
void JonesItemRowGame_Fill(JonesItemRow* pRow, JonesItemRowHeader* pHeader);

// Added: runs one row frame through the pure update and remembers the item of a USE result for
// the next Fill. Refused items are not remembered. pOutput may be NULL.
JonesItemRowResult JonesItemRowGame_Update(JonesItemRow* pRow,
    const JonesItemRowInput* pInput, JonesItemRowOutput* pOutput);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESITEMROWGAME_H
