#ifndef SITH_SITHFIRELIGHT_H
#define SITH_SITHFIRELIGHT_H

#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: realistic flicker for the lighter's dynamic light. Presentation only: the drawn
// light's colour, radius and position are changed, never the thing's light or position, the
// simulation, SITH_RAND or a savegame.

typedef struct sSithFirelightFlicker
{
    float brightness;     // factor on the light's colour
    rdVector3 tint;       // factor per red, green, blue, each <= 1
    float radius;         // factor on minRadius and maxRadius
    rdVector3 offset;     // units, added to the light's position
} SithFirelightFlicker;

// Default off. Off, Apply is a no-op.
void J3DAPI sithFirelight_SetEnabled(bool bEnabled);
bool J3DAPI sithFirelight_IsEnabled(void);

// Pure function of seed and secTime (game seconds). Writes every field of pOut; pOut must not be
// null. Does not touch any global state.
void J3DAPI sithFirelight_Evaluate(uint32_t seed, float secTime, SithFirelightFlicker* pOut);

// True when pThing is the lighter: its template's name is "zippo_glow" (ignoring case), else its
// own name. NULL is false.
bool J3DAPI sithFirelight_IsFlame(const SithThing* pThing);

// No-op when disabled or pThing is not a flame. Otherwise changes only *pLight (red, green, blue,
// minRadius, maxRadius) and *pPos, using pThing->signature as the seed and the render game time
// from sithTime_GetRenderGameTime as the time. pThing itself is never changed.
void J3DAPI sithFirelight_Apply(const SithThing* pThing, rdLight* pLight, rdVector3* pPos);

J3D_EXTERN_C_END
#endif // SITH_SITHFIRELIGHT_H
