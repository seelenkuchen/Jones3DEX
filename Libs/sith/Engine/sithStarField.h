#ifndef SITH_SITHSTARFIELD_H
#define SITH_SITHSTARFIELD_H

#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: the stars and shooting stars of the starry night sky, as data (ADR-0049). Everything here is
// a pure function of its arguments and an own hash: no game random numbers, no clock, no renderer.
// Directions are unit vectors in world space (z up); sizes are pixels of a picture 1440 lines high.

#define SITHSTARFIELD_NUMSTARS       2048u
#define SITHSTARFIELD_NUMSIZES       4u
#define SITHSTARFIELD_MINELEVATION   -5.0f   // degrees, the lowest star
#define SITHSTARFIELD_REFHEIGHT      1440.0f // lines, the picture height the sizes are given for
#define SITHSTARFIELD_MINPIXELSIZE   1.3f    // pixels, no star is drawn thinner

typedef struct sSithStar
{
    rdVector3 dir;       // unit vector from the eye
    rdVector3 color;     // red, green, blue, each 0..1, the largest is 1
    float brightness;    // 0..1, with the fade towards the horizon already in it
    float size;          // width at half brightness
    float twinkleDepth;  // 0..1, the largest part of the brightness the twinkle takes away
    float twinkleRate;   // radians per second
    float twinklePhase;  // radians
} SithStar;

typedef struct sSithShootingStar
{
    rdVector3 startDir;  // where the streak starts
    rdVector3 travelDir; // unit vector at a right angle to startDir, the way it moves
    float headAngle;     // radians travelled from startDir by the head
    float tailAngle;     // radians, the end of the tail, 0 <= tailAngle <= headAngle
    float brightness;    // 0..1, rises quickly and fades at the end of its life
    float size;          // width of the head at half brightness
} SithShootingStar;

// The SITHSTARFIELD_NUMSTARS stars, always the same. Made on the first call; the pointer stays valid
// for the life of the program and must not be written to.
const SithStar* J3DAPI sithStarField_GetStars(void);

// The factor on the star's brightness at secTime (game seconds), between 1 - twinkleDepth and 1.
// pStar must not be null.
float J3DAPI sithStarField_GetTwinkle(const SithStar* pStar, double secTime);

// The width in pixels of a point of the given size in a picture renderHeight lines high, never under
// SITHSTARFIELD_MINPIXELSIZE. *pScale (must not be null) gets the factor on its brightness, below 1
// where the width was raised, so the light it gives off (width squared times brightness) is the same.
float J3DAPI sithStarField_FitSize(float size, float renderHeight, float* pScale);

// True when a shooting star is in the sky at secTime (game seconds) and *pOut is filled. The starts
// are 8 to 18 seconds apart and each lives 0.8 to 1.3 seconds. False leaves *pOut alone; pOut must
// not be null.
bool J3DAPI sithStarField_GetShootingStar(double secTime, SithShootingStar* pOut);

// The direction angle radians along the path of a shooting star. No argument may be null.
void J3DAPI sithStarField_GetPathDir(const SithShootingStar* pShootingStar, float angle, rdVector3* pOut);

J3D_EXTERN_C_END
#endif // SITH_SITHSTARFIELD_H
