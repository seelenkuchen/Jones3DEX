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

// Added: everything one rendered frame tells the wheel. stickX and stickY are the left stick,
// -1..1 with X to the right and Y up. bFocused is the game window's focus, bAllowed the game's
// allowed state.
typedef struct sJonesWeaponWheelInput
{
    uint32_t              msecNow; // real time, milliseconds
    bool                  bButtonHeld;
    float                 stickX;
    float                 stickY;
    bool                  bFocused;
    bool                  bAllowed;
    JonesWeaponWheelPlace aPlaces[JONESWEAPONWHEEL_NUMPLACES];
    SithWeaponId          weaponInHand;
} JonesWeaponWheelInput;

// Added: the wheel's action for this frame. TOGGLE sends the WEAPONTOGGLE key; SELECT sends the
// select key of weaponId. NONE sends nothing.
typedef enum eJonesWeaponWheelResult
{
    JONESWEAPONWHEEL_RESULT_NONE = 0,
    JONESWEAPONWHEEL_RESULT_TOGGLE,
    JONESWEAPONWHEEL_RESULT_SELECT,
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
// until then the weapon in hand stays marked and a release picks nothing. A time jump (clock
// going backwards or a frame long enough that a closed press is released at 200 ms or more)
// never opens and picks in the same frame. A NULL pInput changes nothing and returns NONE;
// pOutput may be NULL.
JonesWeaponWheelResult JonesWeaponWheel_Update(const JonesWeaponWheelInput* pInput,
    JonesWeaponWheelOutput* pOutput);

// Added: the state for drawing; the returned pointer stays valid until the next update or reset.
const JonesWeaponWheelState* JonesWeaponWheel_GetState(void);
bool JonesWeaponWheel_IsOpen(void);

// Added: reads the pad for one rendered frame through the platform column. It writes msecNow,
// bButtonHeld, stickX, stickY (the left stick) and bFocused and leaves bAllowed, aPlaces and
// weaponInHand as the caller set them. Implemented in Platform/Null (no pad: released and
// centred) and Platform/Babylon (the live InputState, the pad used last and every joystick
// control bound to WEAPONTOGGLE).
void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONWHEEL_H
