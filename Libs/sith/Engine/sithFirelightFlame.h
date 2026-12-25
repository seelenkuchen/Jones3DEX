#ifndef SITH_SITHFIRELIGHTFLAME_H
#define SITH_SITHFIRELIGHTFLAME_H

#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: presentation-only flame motion and glow pulse for the lighter's flame quads and glow
// sprite, in step with sithFirelight's light flicker.

typedef struct sSithFirelightFlame
{
    float height;
    float width;
    float leanX;
    float leanZ;
    float glowScale;
} SithFirelightFlame;

// Pure function of seed and secTime (game seconds). Writes every field of pOut; pOut must not be
// null. Does not touch any global state.
void J3DAPI sithFirelightFlame_Evaluate(uint32_t seed, float secTime, SithFirelightFlame* pOut);

// Sets the draw-only pose or glow scale for pThing's draw: a glow sprite gets its scale from its
// own signature, and a player gets the pose from the glow sprite attached to it (the glow's
// signature). Nothing when disabled or NULL. No glow, no pose.
void J3DAPI sithFirelightFlame_BeginDraw(const SithThing* pThing);

// Clears the flame pose and resets the sprite draw scale to 1.
void sithFirelightFlame_EndDraw(void);

J3D_EXTERN_C_END
#endif // SITH_SITHFIRELIGHTFLAME_H
