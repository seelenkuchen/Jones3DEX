// Added: the shared stick pointing rule; see JonesWheelPointing.h.
#include "JonesWheelPointing.h"

#include <math.h>

#define JONESWHEELPOINTING_RADTODEG 57.29577951308232f

static float JonesWheelPointing_StickAngleDegrees(float x, float y)
{
    float angle = atan2f(x, y) * JONESWHEELPOINTING_RADTODEG; // top 0, clockwise positive
    if ( angle < 0.0f )
    {
        angle += 360.0f;
    }

    return angle;
}

static float JonesWheelPointing_AngleDifference(float angle, float reference)
{
    float diff = angle - reference;
    while ( diff > 180.0f )
    {
        diff -= 360.0f;
    }
    while ( diff < -180.0f )
    {
        diff += 360.0f;
    }

    return diff;
}

void JonesWheelPointing_Begin(JonesWheelPointing* pState, float stickX, float stickY,
    int initialPlace)
{
    if ( !pState )
    {
        return;
    }

    pState->pointedPlace = initialPlace;
    pState->bHasPointed  = false;

    const float length = sqrtf(stickX * stickX + stickY * stickY);
    pState->bPointAwaitNeutral = length >= JONESWHEELPOINTING_THRESHOLD;
    pState->openingAngleDegrees = pState->bPointAwaitNeutral
        ? JonesWheelPointing_StickAngleDegrees(stickX, stickY)
        : 0.0f;
}

void JonesWheelPointing_Update(JonesWheelPointing* pState, float stickX, float stickY,
    int numPlaces)
{
    if ( !pState || numPlaces <= 0 )
    {
        return;
    }

    if ( pState->bPointAwaitNeutral )
    {
        const float length = sqrtf(stickX * stickX + stickY * stickY);
        if ( !(length >= JONESWHEELPOINTING_THRESHOLD) )
        {
            // Added: returning below the threshold once starts pointing.
            pState->bPointAwaitNeutral = false;
        }
        else
        {
            const float angle = JonesWheelPointing_StickAngleDegrees(stickX, stickY);
            const float diff  = JonesWheelPointing_AngleDifference(angle,
                pState->openingAngleDegrees);
            if ( fabsf(diff) > JONESWHEELPOINTING_TURN_DEGREES )
            {
                // Added: a turn of more than 20 degrees from the opening direction starts
                // pointing while the stick stays past the threshold.
                pState->bPointAwaitNeutral = false;
            }
        }
    }

    if ( pState->bPointAwaitNeutral )
    {
        return;
    }

    const float length = sqrtf(stickX * stickX + stickY * stickY);
    if ( !(length >= JONESWHEELPOINTING_THRESHOLD) )
    {
        // Added: centre keeps the last place, and NaN counts as centre too.
        return;
    }

    const float angle = JonesWheelPointing_StickAngleDegrees(stickX, stickY);
    const float step  = 360.0f / (float)numPlaces;

    int candidate = (int)lroundf(angle / step) % numPlaces;
    if ( candidate < 0 )
    {
        candidate += numPlaces;
    }

    if ( pState->bHasPointed
        && pState->pointedPlace >= 0
        && pState->pointedPlace < numPlaces )
    {
        const float center = (float)pState->pointedPlace * step;
        const float diff   = JonesWheelPointing_AngleDifference(angle, center);

        // Added: the current place keeps a 3 degree hold past its border so a stick on the edge
        // does not flicker between two neighbours.
        if ( fabsf(diff) <= step * 0.5f + JONESWHEELPOINTING_BORDER_HOLD_DEGREES )
        {
            return;
        }
    }

    pState->pointedPlace = candidate;
    pState->bHasPointed  = true;
}
