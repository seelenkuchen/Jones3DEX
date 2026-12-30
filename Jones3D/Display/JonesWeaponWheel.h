// Added: the weapon wheel's pure state machine (E1 slice 1). It turns the per-frame pad state
// and the twelve places into at most one action: the draw/holster toggle or the select key of a
// weapon. It reads no game state and changes none; the game layer fills the input from the live
// simulation and acts on the output. The state is exposed for the drawing slice.
#ifndef JONES3D_DISPLAY_JONESWEAPONWHEEL_H
#define JONES3D_DISPLAY_JONESWEAPONWHEEL_H
#include <j3dcore/j3d.h>
#include <sith/types.h>
#include <stdbool.h>
#include <stdint.h>

J3D_EXTERN_C_START

#define JONESWEAPONWHEEL_NUMPLACES             12
#define JONESWEAPONWHEEL_HOLD_MS                200u
#define JONESWEAPONWHEEL_POINT_THRESHOLD        0.5f
#define JONESWEAPONWHEEL_BORDER_HOLD_DEGREES    3.0f

// Added: one fixed wheel place. owned and available are the two tests sithWeapon_SelectWeapon
// makes (owned is an item count above zero, available its inventory status).
typedef struct sJonesWeaponWheelPlace
{
    SithWeaponId weaponId;
    bool         bOwned;
    bool         bAvailable;
} JonesWeaponWheelPlace;

// Added: everything one rendered frame tells the wheel. stickX and stickY are the pointing
// input, -1..1 with X to the right and Y up. bButtonHeld is the draw control the game layer
// chose (the pad button or the keyboard's Q). bFocused is the game window's focus, bAllowed
// the game's allowed state.
// bKeyHeld, mouseDeltaX and mouseDeltaY are the raw readers' additions: Q held and the mouse
// movement since the previous read in mouse units (160 units length 1, Y up positive); the
// state machine ignores them. bHealthKeyHeld is true when any keyboard key bound to HEALTH is
// held, bSetButtonHeld when the right mouse button is held, and pageSteps the whole vertical
// wheel notches since the previous read (sign kept; fractions stay for the next read). bOtherPage
// is set while the wheel shows another page (the healing page): the weapon places are not
// pointed at and a normal release returns OTHERPAGE.
// bUnopenedReleaseIsTap lets a tracked press released before the wheel opened return TOGGLE
// even at 200 ms or more, the Health key's tap at a low frame rate; false keeps the 200 ms
// limit. The game layer sets it only while the Health key owns the press.
typedef struct sJonesWeaponWheelInput
{
    uint32_t              msecNow; // real time, milliseconds
    bool                  bButtonHeld;
    bool                  bKeyHeld;
    bool                  bHealthKeyHeld;
    bool                  bSetButtonHeld;
    bool                  bUnopenedReleaseIsTap;
    int                   pageSteps;
    float                 stickX;
    float                 stickY;
    double                mouseDeltaX;
    double                mouseDeltaY;
    bool                  bFocused;
    bool                  bAllowed;
    bool                  bOtherPage;
    JonesWeaponWheelPlace aPlaces[JONESWEAPONWHEEL_NUMPLACES];
    SithWeaponId          weaponInHand;
} JonesWeaponWheelInput;

// Added: the wheel's action for this frame. TOGGLE sends the WEAPONTOGGLE key; SELECT sends the
// select key of weaponId; OTHERPAGE reports a normal release while another page was shown and
// sends no weapon key. NONE sends nothing.
typedef enum eJonesWeaponWheelResult
{
    JONESWEAPONWHEEL_RESULT_NONE = 0,
    JONESWEAPONWHEEL_RESULT_TOGGLE,
    JONESWEAPONWHEEL_RESULT_SELECT,
    JONESWEAPONWHEEL_RESULT_OTHERPAGE,
} JonesWeaponWheelResult;

typedef struct sJonesWeaponWheelOutput
{
    JonesWeaponWheelResult result;
    SithWeaponId           weaponId; // SELECT: the weapon at the chosen place
} JonesWeaponWheelOutput;

// Added: the state the drawing slice reads. pointedPlace is an index into aPlaces or -1 for no
// place. bHasPointed is true once the stick has counted as pointing since opening, whether or
// not it has returned to the centre.
typedef struct sJonesWeaponWheelState
{
    bool                  bOpen;
    uint32_t              msecOpenSince;
    int                   pointedPlace;
    bool                  bHasPointed;
    JonesWeaponWheelPlace aPlaces[JONESWEAPONWHEEL_NUMPLACES];
} JonesWeaponWheelState;

// Added: returns to the start: closed, no pointed place, no tracked press, and the button must
// be released once before a new press can act. Places are cleared.
void JonesWeaponWheel_Reset(void);

// Added: advances the state machine by one rendered frame. A press that begins outside
// bAllowed/bFocused does nothing, also on release. A tap released within 200 ms returns TOGGLE;
// a hold of 200 ms opens the wheel and a release picks the pointed place when it is owned,
// available and not the weapon in hand. A stick already deflected at opening does not point
// until it has been below 0.5 once or turned more than 20 degrees from its opening direction;
// until then the weapon in hand stays marked and a release picks nothing. While bOtherPage is
// set the weapon places are not pointed at and a normal release returns OTHERPAGE; when it
// clears while open pointing starts again as at opening. A time jump (clock going backwards or
// a frame long enough that a closed press is released at 200 ms or more) never opens and picks
// in the same frame; with bUnopenedReleaseIsTap set, a normal release of a tracked press before
// the wheel opened returns TOGGLE however long the press lasted, while a press that began
// outside bAllowed/bFocused, a clock going backwards, a refusal, a release with the wheel open
// and a release on another page still never tap. Refusals close with NONE. A NULL pInput changes
// nothing and returns NONE; pOutput may be NULL.
JonesWeaponWheelResult JonesWeaponWheel_Update(const JonesWeaponWheelInput* pInput,
    JonesWeaponWheelOutput* pOutput);

// Added: the state for drawing; the returned pointer stays valid until the next update or reset.
const JonesWeaponWheelState* JonesWeaponWheel_GetState(void);
bool JonesWeaponWheel_IsOpen(void);

// Added: reads the raw devices for one rendered frame through the platform column. It writes
// msecNow, bButtonHeld (the pad's WEAPONTOGGLE binding), bKeyHeld (Q held), bHealthKeyHeld (any
// keyboard key bound to HEALTH held), bSetButtonHeld (right mouse button), pageSteps (whole
// wheel notches since the previous read, fractions kept, sign kept), stickX, stickY (the left
// stick), mouseDeltaX, mouseDeltaY (mouse motion since the previous read in mouse units, 160
// units length 1, Y up positive) and bFocused, and leaves bAllowed, aPlaces, weaponInHand and
// bButtonHeld's keyboard choice to the game layer. Implemented in Platform/Null (no devices:
// released, centred, no mouse motion, no wheel steps) and Platform/Babylon (the live InputState,
// the pad used last and every joystick control bound to WEAPONTOGGLE).
void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut);

// Added: forgets mouse motion and wheel notches not yet read, so the next read reports none.
// Called on a reset.
void JonesWeaponWheelInput_Reset(void);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONWHEEL_H
