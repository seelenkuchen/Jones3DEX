// Added: the shared stick pointing rule of the weapon wheel and the healing page. It turns a
// left-stick deflection into one of a ring of places: place 0 is centred at the top and places
// run clockwise, each place owning a step of 360/numPlaces degrees with a 3 degree hold past its
// border. A stick already pushed when pointing starts waits for the centre or a turn of more
// than 20 degrees from its opening direction. The centre keeps the last mark and NaN counts as
// the centre. Pure: it reads only its arguments.
#ifndef JONES3D_DISPLAY_JONESWHEELPOINTING_H
#define JONES3D_DISPLAY_JONESWHEELPOINTING_H
#include <j3dcore/j3d.h>
#include <stdbool.h>

J3D_EXTERN_C_START

#define JONESWHEELPOINTING_THRESHOLD           0.5f
#define JONESWHEELPOINTING_BORDER_HOLD_DEGREES 3.0f
#define JONESWHEELPOINTING_TURN_DEGREES        20.0f

typedef struct sJonesWheelPointing
{
    int   pointedPlace;
    bool  bHasPointed;
    bool  bPointAwaitNeutral;
    float openingAngleDegrees;
} JonesWheelPointing;

// Added: starts pointing at initialPlace (or -1 for no place) with the given stick. Nothing is
// picked until a later update points; a stick already past the threshold waits for the centre
// or a turn of more than 20 degrees. A NULL state is ignored.
void JonesWheelPointing_Begin(JonesWheelPointing* pState, float stickX, float stickY,
    int initialPlace);

// Added: advances pointing by one frame with numPlaces places in the ring. Updates pointedPlace
// and bHasPointed; NaN counts as the centre and keeps the last mark. A NULL state or a non-positive
// number of places changes nothing.
void JonesWheelPointing_Update(JonesWheelPointing* pState, float stickX, float stickY,
    int numPlaces);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWHEELPOINTING_H
