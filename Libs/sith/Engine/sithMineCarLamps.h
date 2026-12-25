#ifndef SITH_SITHMINECARLAMPS_H
#define SITH_SITHMINECARLAMPS_H

#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: a minecar's head light and red rear light get brighter and larger with its speed and
// flicker a little near top speed. Presentation only: a drawn light's colour and radius are
// changed, never the car, its lamps, the simulation, SITH_RAND or a savegame.

typedef struct sSithMineCarLampFactors
{
    float headBrightness; // factor on the head light's colour
    float headRadius;     // factor on the head light's minRadius and maxRadius
    float rearBrightness; // factor on the rear light's colour
    float rearRadius;     // factor on the rear light's minRadius and maxRadius
    float rearHeat;       // least green and blue of the rear light, as a share of its red, 0..0.15
} SithMineCarLampFactors;

// Default off. Off, both Apply functions are no-ops.
void J3DAPI sithMineCarLamps_SetEnabled(bool bEnabled);
bool J3DAPI sithMineCarLamps_IsEnabled(void);

// Pure function of seed, speed (units per second, the sign is ignored) and secTime (game seconds).
// Writes every field of pOut; a NULL pOut is a no-op. A speed or time that is not finite gives the
// factors that change nothing (1, and 0 for rearHeat). Does not touch any global state.
void J3DAPI sithMineCarLamps_Evaluate(uint32_t seed, float speed, float secTime, SithMineCarLampFactors* pOut);

// True when pThing moves on the minecar physics and already has the user block of a minecar with
// lamps, driven by the player or an enemy. Track trucks, jeeps and boulders share the physics and
// the block but are false, as is NULL.
bool J3DAPI sithMineCarLamps_IsMineCar(const SithThing* pThing);

// Returns the minecar pThing is attached to when pThing is one of that car's rear lights, else NULL.
// The car stays owned by the world. NULL gives NULL.
const SithThing* J3DAPI sithMineCarLamps_GetRearLightCar(const SithThing* pThing);

// No-op when disabled, pLight is NULL or pThing is not a minecar. Otherwise changes only the red,
// green, blue, minRadius and maxRadius of *pLight, the drawn copy of the car's head light. The seed
// is the car's signature, the speed its velocity and the time sithTime_GetRenderGameTime.
void J3DAPI sithMineCarLamps_ApplyHeadLight(const SithThing* pThing, rdLight* pLight);

// The same for the drawn copy of a rear light; pThing is the light thing. The radius stays as it is
// without per-pixel lighting, where a larger light would show on whole wall polygons.
void J3DAPI sithMineCarLamps_ApplyRearLight(const SithThing* pThing, rdLight* pLight);

J3D_EXTERN_C_END
#endif // SITH_SITHMINECARLAMPS_H
