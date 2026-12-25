// Added: the weapon wheel's virtual mouse pointer; see JonesWeaponWheelPointer.h.
#include "JonesWeaponWheelPointer.h"

#include <math.h>

#define JONESWEAPONWHEELPOINTER_UNITSPERLENGTH 160.0

void JonesWeaponWheelPointer_Reset(JonesWeaponWheelPointer* pPointer)
{
    if ( !pPointer )
    {
        return;
    }

    pPointer->x = 0.0;
    pPointer->y = 0.0;
}

void JonesWeaponWheelPointer_Add(JonesWeaponWheelPointer* pPointer, double dx, double dy)
{
    if ( !pPointer || !isfinite(dx) || !isfinite(dy) )
    {
        return;
    }

    double x = pPointer->x + dx / JONESWEAPONWHEELPOINTER_UNITSPERLENGTH;
    double y = pPointer->y + dy / JONESWEAPONWHEELPOINTER_UNITSPERLENGTH;
    if ( !isfinite(x) || !isfinite(y) )
    {
        return;
    }

    const double length = hypot(x, y);
    if ( !isfinite(length) )
    {
        return;
    }

    if ( length > 1.0 )
    {
        x /= length;
        y /= length;
    }

    pPointer->x = x;
    pPointer->y = y;
}

double JonesWeaponWheelPointer_GetX(const JonesWeaponWheelPointer* pPointer)
{
    return pPointer ? pPointer->x : 0.0;
}

double JonesWeaponWheelPointer_GetY(const JonesWeaponWheelPointer* pPointer)
{
    return pPointer ? pPointer->y : 0.0;
}
