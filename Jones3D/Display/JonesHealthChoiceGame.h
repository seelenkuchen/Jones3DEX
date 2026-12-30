// Added: the weapon wheel's healing item choice. It follows the assigned slots' active state
// or the Health key part, mutes the pad's health and lighter bindings while a pad-opened wheel
// is open, drives the pure healing page and queues its one-shot use request. A keyboard-opened
// wheel reaches the page through the page actions the wheel game offers.
#ifndef JONES3D_DISPLAY_JONESHEALTHCHOICEGAME_H
#define JONES3D_DISPLAY_JONESHEALTHCHOICEGAME_H
#include <j3dcore/j3d.h>
#include <Jones3D/Display/JonesHealthPage.h>
#include <stdbool.h>

J3D_EXTERN_C_START

// Added: what one healing page place shows, refreshed while the pad wheel is open. itemId is
// the place's inventory id; count is its carried amount clamped at zero; bCarried ignores the
// temporary disabled bit; bUsable also requires availability and the poison kit rule.
typedef struct sJonesHealthChoicePlaceSnapshot
{
    int  itemId;
    int  count;
    bool bCarried;
    bool bUsable;
} JonesHealthChoicePlaceSnapshot;

// Added: the drawing slice's snapshot of the healing page, refreshed while the wheel is open and
// kept through the closing fade. bPageShown tells which page the fade draws; a new opening
// starts with the weapon page. pointedPlace is a place index or -1; bHasPointed says whether the
// stick has pointed since the page opened; setItem is 0 for Automatic; bPoisoned is Indy's
// poisoned flag.
typedef struct sJonesHealthChoiceSnapshot
{
    bool                           bValid;
    bool                           bPageShown;
    int                            pointedPlace;
    bool                           bHasPointed;
    int                            setItem;
    bool                           bPoisoned;
    JonesHealthChoicePlaceSnapshot aPlaces[JONESHEALTHPAGE_NUMPLACES];
} JonesHealthChoiceSnapshot;

// Added: returns to the start: unmutes both pad bindings, sets the choice inactive, resets the
// healing page, drops any offered wheel frame and use request and clears the snapshot. Called
// from every reset path of the weapon wheel.
void JonesHealthChoiceGame_Reset(void);

// Added: offers the wheel frame's pointing stick and whether its normal release happened on the
// healing page. JonesWeaponWheelGame calls this once per active rendered frame; the next
// JonesHealthChoiceGame_UpdateFrame consumes it.
void JonesHealthChoiceGame_OfferWheelFrame(float stickX, float stickY, bool bReleasedOnPage);

// Added: offers the keyboard wheel's page actions for the next update: show the healing page
// with nothing marked, go back to the weapon page, and a right click that sets or clears the
// marked item. The pad reaches them through its own health and lighter edges.
void JonesHealthChoiceGame_OfferPage(bool bShow, bool bBack, bool bSet);

// Added: true while the healing page is shown (the wheel's other page). False when closed, on
// the weapon page, with the QOL improvements off or with the pad part inactive.
bool JonesHealthChoiceGame_IsPageShown(void);

// Added: runs one rendered frame, right after JonesWeaponSlotsGame_UpdateFrame. Sets the choice
// active with the slots' active state or the Health key part (always inactive when the QOL
// improvements are off). Reads the pad's health and lighter buttons, mutes both bindings while a
// pad-opened wheel is open (both pages) and keeps each muted until its button reads released
// once, also in refused states. Drives the healing page with the offered wheel frame, the pad
// edges and the offered page actions; a SET applies sithHealthChoice_Set, a USE calls
// sithHealthChoice_RequestUse for the next tick. Refused frames drop a waiting use request.
void JonesHealthChoiceGame_UpdateFrame(void);

// Added: the healing page snapshot for the drawing slice; stays valid until Reset.
const JonesHealthChoiceSnapshot* JonesHealthChoiceGame_GetSnapshot(void);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESHEALTHCHOICEGAME_H
