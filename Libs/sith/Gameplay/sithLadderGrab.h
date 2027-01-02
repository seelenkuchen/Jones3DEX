// Added: the Auto-grab ladders option (`gameplay.autoGrabLadders`). Indy grabs a ladder or a
// climbable wall by himself when he moves straight into it. This file only decides when; the search
// and the mount are the Jump key's own, in sithPlayerControls. The option is on by default in
// Enhanced builds, and locked off in the Retail profile, QOL-off builds and speedrun builds.
#ifndef SITH_SITHLADDERGRAB_H
#define SITH_SITHLADDERGRAB_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>

J3D_EXTERN_C_START

#define SITHLADDERGRAB_CFG_GAMEPLAY_AUTOGRABLADDERS "gameplay.autoGrabLadders"

// Added: reads gameplay.autoGrabLadders once at startup. A missing key keeps the build default and
// is not written; Retail, QOL-off and speedrun builds stay off.
void sithLadderGrab_LoadConfig(void);

// Added: the running switch. The setter changes the value and, once the config has started, writes
// its key only when the value actually changes. A QOL-off or speedrun build ignores the setter and
// always reports off.
int sithLadderGrab_IsEnabled(void);
void J3DAPI sithLadderGrab_SetEnabled(int bEnabled);

// Added: forgets the held time, the wall Indy left and the input that climbs up. For a level or save
// load, a teleport and a death.
void sithLadderGrab_Reset(void);

// Added: one tick of bookkeeping. Call once per tick from sithPlayerControls_Process with the
// virtual keys cleared, before its first return. It remembers the wall Indy climbs, so that he
// doesn't grab again right after he left it, drops the held time when a tick went by without the
// checks below, and ends the climb-up input below.
void J3DAPI sithLadderGrab_BeginFrame(const SithThing* pThing);

// Added: whether a search for a wall is worth it in this tick: Indy stands, walks or runs on the
// ground, is free to move, and a movement input is held that may grab. A partly pushed stick never
// may. Call after sithModernControls_Update.
bool J3DAPI sithLadderGrab_WantsWall(const SithThing* pThing);

// Added: whether Indy grabs pSurf, the climbable surface the Jump key's search found, or NULL. The
// movement input itself has to point at it. A fully pushed stick grabs at once, keys after 0.2 s of
// game time.
bool J3DAPI sithLadderGrab_ShouldGrab(const SithSurface* pSurf, float secDeltaTime);

// Added: remembers the movement input of an automatic grab as the one that climbs up. Call right
// after the mount, in the tick ShouldGrab allowed it.
void sithLadderGrab_StartClimbUp(void);

// Added: true while the input of the automatic grab stays held, whatever its direction on the
// screen: it asked for "into the wall", which on the wall is up. Ends for good when the input is
// released, when it turns more than 45 degrees from where it was at the grab, and when Indy leaves
// the wall. Then the directions are the tank-style ones again. Decided in BeginFrame.
bool sithLadderGrab_IsClimbUpHeld(void);

J3D_EXTERN_C_END
#endif // SITH_SITHLADDERGRAB_H
