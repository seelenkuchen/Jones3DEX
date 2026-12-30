#ifndef SITH_SITHQUICKSELECT_H
#define SITH_SITHQUICKSELECT_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: what the HUD quick-select buttons would do right now and what the D-pad display shows.
// Every function is read-only: it changes no thing, inventory, global or COG state. A NULL thing
// or a thing that is not a player is safe and returns 0, SITHWEAPON_NO_WEAPON or false. The press
// getters keep the press's availability test; the display getters ignore the temporary disabled bit.

// Added: the inventory id the health button would use. When the healing item choice is active
// and set, 39/49/38/48 wins if owned and available, otherwise the automatic order falls back.
// A chosen 46 poison kit wins if it is carried and Indy is poisoned; if carried and not
// poisoned the press refuses it with 0 and does not fall through to another item. A chosen kit
// that is not carried falls back like any other missing choice. The automatic order is only the
// first SITHHEALTHCHOICE_NUMAUTOITEMS items, 39 small herbs, 49 small health pack, 38 big herbs,
// 48 big health pack, and never the poison kit; 0 when none is usable. Changes no state.
int J3DAPI sithQuickSelect_GetHealthItem(SithThing* pThing);

// Added: true when the player carries the health item, ignoring the temporary disabled bit (the
// D-pad display's test). False for NULL, a non-player, an invalid item id or an unowned item.
// Changes no state.
bool J3DAPI sithQuickSelect_CarriesHealthItem(SithThing* pThing, int itemId);

// Added: true when the item can be used right now: a valid id, carried, available (not
// temporarily disabled), and the poison kit only while Indy is poisoned. Changes no state.
bool J3DAPI sithQuickSelect_CanUseHealthItemNow(SithThing* pThing, int itemId);

// Added: the inventory id the D-pad display shows for health: when the healing item choice is
// active and set, that item if it is owned and available ignoring the disabled bit (the chosen
// 46 poison kit is shown whether or not Indy is poisoned), otherwise the first owned and
// available one in the automatic order 39 small herbs, 49 small health pack, 38 big herbs, 48
// big health pack, ignoring the disabled bit and never the poison kit; or 0 when there is none.
// Changes no state.
int J3DAPI sithQuickSelect_GetCarriedHealthItem(SithThing* pThing);

// Added: the weapon id the next/previous weapon button would draw, SITHWEAPON_NO_WEAPON when the
// press would put the current weapon away, or the current weapon's id when the press would change
// nothing (nothing found, not owned, not available, already in hand). While a weapon change is in
// progress the answer is as if that change had finished: the selected weapon is the one in hand
// and a deselected player weapon is the last weapon. Changes no state.
SithWeaponId J3DAPI sithQuickSelect_GetNextWeapon(SithThing* pThing);
SithWeaponId J3DAPI sithQuickSelect_GetPreviousWeapon(SithThing* pThing);

// Added: the weapon in hand once any weapon change in progress has finished: selectedWeaponID
// while a change is in progress, otherwise curWeaponID. SITHWEAPON_NO_WEAPON for empty hands,
// NULL and non-player things. Changes no state.
SithWeaponId J3DAPI sithQuickSelect_GetWeaponInHand(const SithThing* pThing);

// Added: the weapon a tap of the draw/holster key draws, for the weapon wheel's Q badge: the
// wheel weapon in hand if one is in hand, otherwise the machete while Indy is under water and
// else the last player weapon the key selects. SITHWEAPON_NO_WEAPON for NULL and non-player
// things, and the last weapon may be NO_WEAPON or not one of the wheel's places. Changes no
// state.
SithWeaponId J3DAPI sithQuickSelect_GetDrawWeapon(const SithThing* pThing);

// Added: true when the lighter is the effective weapon in hand. Changes no state.
bool J3DAPI sithQuickSelect_IsLighterInHand(const SithThing* pThing);

// Added: true when the lighter is owned and available, the same test sithWeapon_SelectWeapon
// makes for SITHWEAPON_ZIPPO. Changes no state.
bool J3DAPI sithQuickSelect_HasLighter(SithThing* pThing);

// Added: true when the lighter is owned and available, ignoring the disabled bit. Changes no state.
bool J3DAPI sithQuickSelect_CarriesLighter(SithThing* pThing);

// Added: true while the game has temporarily disabled the weapons for a climb, whip swing or
// swim (the disabled bit of SITHWEAPON_FISTS). Changes no state.
bool J3DAPI sithQuickSelect_AreWeaponsDisabled(const SithThing* pThing);

J3D_EXTERN_C_END
#endif // SITH_SITHQUICKSELECT_H
