// Added: the weapon wheel's virtual mouse pointer. It starts at the centre, adds mouse motion
// and stays inside the unit circle so the wheel's existing 0.5 pointing threshold is reached
// after 80 mouse units (160 units are length 1, Y up positive). Pure and game-agnostic.
#ifndef JONES3D_DISPLAY_JONESWEAPONWHEELPOINTER_H
#define JONES3D_DISPLAY_JONESWEAPONWHEELPOINTER_H
#include <j3dcore/j3d.h>
#include <stdbool.h>

J3D_EXTERN_C_START

typedef struct sJonesWeaponWheelPointer
{
    double x;
    double y;
} JonesWeaponWheelPointer;

// Added: puts the pointer at the centre (0, 0). A NULL pointer is ignored.
void JonesWeaponWheelPointer_Reset(JonesWeaponWheelPointer* pPointer);

// Added: adds mouse motion in mouse units (160 units are length 1, X right and Y up) and
// clamps the result to length 1. NaN or infinite movement is ignored. A NULL pointer is
// ignored.
void JonesWeaponWheelPointer_Add(JonesWeaponWheelPointer* pPointer, double dx, double dy);

// Added: the pointer position, in -1..1 on each axis; 0 for a NULL pointer.
double JonesWeaponWheelPointer_GetX(const JonesWeaponWheelPointer* pPointer);
double JonesWeaponWheelPointer_GetY(const JonesWeaponWheelPointer* pPointer);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONWHEELPOINTER_H
