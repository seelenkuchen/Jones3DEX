// Added: the pure state of the weapon wheel's healing page. It sees only the page inputs and
// outputs at most one action: none, use an item or set an item (0 makes the choice automatic).
// It knows nothing of pads or inventory. Five places follow sithHealthChoice_aItems: 39 small
// herbs, 49 small health pack, 38 big herbs, 48 big health pack, 46 poison kit.
#ifndef JONES3D_DISPLAY_JONESHEALTHPAGE_H
#define JONES3D_DISPLAY_JONESHEALTHPAGE_H
#include <j3dcore/j3d.h>
#include <Jones3D/Display/JonesWheelPointing.h>
#include <sith/Gameplay/sithHealthChoice.h>
#include <stdbool.h>

J3D_EXTERN_C_START

#define JONESHEALTHPAGE_NUMPLACES SITHHEALTHCHOICE_NUMITEMS

typedef struct sJonesHealthPagePlaceInput
{
    bool bCarried;
    bool bUsable;
} JonesHealthPagePlaceInput;

// Added: everything one rendered frame tells the healing page. bWheelOpen is true only for an
// open weapon wheel that is allowed. bReleasedOnPage is true on the frame the wheel is released
// while the page is shown. bHealthPressed and bLighterPressed are the pad's two edges: health
// shows the page on the weapon page and sets while shown, lighter goes back. bShowPressed shows
// the page without setting (the Health-key wheel opening or switching to the page), bSetPressed
// sets the marked item (the right mouse button) and bBackPressed goes back to the weapon page.
// setItem is the currently set healing item id, or 0 for automatic.
typedef struct sJonesHealthPageInput
{
    bool                       bWheelOpen;
    bool                       bReleasedOnPage;
    float                      stickX;
    float                      stickY;
    bool                       bHealthPressed;
    bool                       bLighterPressed;
    bool                       bShowPressed;
    bool                       bSetPressed;
    bool                       bBackPressed;
    JonesHealthPagePlaceInput  aPlaces[JONESHEALTHPAGE_NUMPLACES];
    int                        setItem;
} JonesHealthPageInput;

typedef enum eJonesHealthPageResult
{
    JONESHEALTHPAGE_RESULT_NONE = 0,
    JONESHEALTHPAGE_RESULT_USE,
    JONESHEALTHPAGE_RESULT_SET,
} JonesHealthPageResult;

typedef struct sJonesHealthPageOutput
{
    JonesHealthPageResult result;
    int                   itemId; // USE: the item used; SET: the item to set (0 automatic)
} JonesHealthPageOutput;

typedef struct sJonesHealthPage
{
    JonesWheelPointing pointing;
    bool               bShown;
    bool               bSuppressUse;
} JonesHealthPage;

// Added: the item id of a place in place order, or 0 for a place out of range.
int JonesHealthPage_GetItem(int place);

// Added: returns to closed on the weapon page with nothing marked.
void JonesHealthPage_Reset(JonesHealthPage* pPage);

// Added: advances one rendered frame. On the weapon page a show edge (the pad's health edge or
// bShowPressed) shows the page with nothing marked; while shown a set edge (the pad's health
// edge or bSetPressed) sets the marked carried item (or toggles the already set item back to 0),
// a back edge (the pad's lighter edge or bBackPressed) returns to the weapon page, pointing with
// the shared rule marks one of five places, and a release on the page uses the marked place when
// it was pointed at on this visit, is usable and nothing was set since the mark moved. Setting
// wins over going back in the same frame; the press that opens the page does not also set. The
// wheel closing or being refused closes the page without an action. A NULL page changes nothing;
// pOutput may be NULL.
JonesHealthPageResult JonesHealthPage_Update(JonesHealthPage* pPage,
    const JonesHealthPageInput* pInput, JonesHealthPageOutput* pOutput);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESHEALTHPAGE_H
