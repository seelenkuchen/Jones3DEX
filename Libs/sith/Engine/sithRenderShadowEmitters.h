#ifndef SITH_SITHRENDERSHADOWEMITTERS_H
#define SITH_SITHRENDERSHADOWEMITTERS_H

#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: M11.4b. Collects the frame's torch shadow emitters: flames that add no light but whose shadow
// darkens the baked light. Presentation only; nothing here reaches the camera light list, the CPU
// lighting, the simulation or a savegame.

// The baked light near a flame is about 20-40 % above the light 0.6 units away (the same survey as the
// model table). Removing only that share left the shadow almost invisible in play, so the owner chose a
// stronger, longer one (2026-11-30): up to half the baked light, fading out over one unit.
#define SITHRENDERSHADOWEMITTERS_REACH    1.0f
#define SITHRENDERSHADOWEMITTERS_STRENGTH 0.5f

// Added: M11.4b. The renderer only shadows flames within about two units plus their reach of the focus;
// farther ones are never chosen, so they are not worth one of the list's slots.
#define SITHRENDERSHADOWEMITTERS_MAXDISTANCE 2.0f

// True when pModelName is a listed flame or lamp model; sets its flame offset and strength scale.
bool sithRenderShadowEmitters_FindModel(const char* pModelName, float* pZOffset, float* pScale);

// True when pModelName is a listed open flame (torch, bowl, fire), ignoring case. False for NULL,
// unknown names and the lanterns and lamps whose flame is behind glass or electric.
bool sithRenderShadowEmitters_IsOpenFlame(const char* pModelName);

// Empties the frame's emitter list.
void sithRenderShadowEmitters_Begin(void);

// Appends an emitter when pThing is a listed model that adds no dynamic light itself.
void sithRenderShadowEmitters_AddThing(const SithThing* pThing);

// Added: M11.4b. Adds every non-free thing in pWorld. A flame just outside the view still shadows into
// it, so emitters come from every thing near the camera, not only the drawn ones. NULL world: no-op.
void sithRenderShadowEmitters_AddWorldThings(const SithWorld* pWorld);

// Hands the frame's list to the renderer.
void sithRenderShadowEmitters_End(void);

J3D_EXTERN_C_END

#endif // SITH_SITHRENDERSHADOWEMITTERS_H
