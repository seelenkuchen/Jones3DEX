// Added: Faster moves, drawing and putting away. The item's own script plays the animation and sets
// the time that blocks the next action (SetMountWait), so both are sped up together while the script
// handles the change. Everything else follows the animation or that time: the model in the hand, the
// sounds and the lighter's flame come from the animation's markers; firing, climbing, pushing, the
// scripts waiting for an empty hand and a choice that waits for its turn ask for the mount time.
// The quick whip sends its own messages and isn't touched.
#ifndef SITH_SITHFASTMOUNT_H
#define SITH_SITHFASTMOUNT_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: put around the SELECTED or DESELECTED message that starts an ordinary weapon change. Does
// nothing for anyone but a player and while the option is off.
void J3DAPI sithFastMount_BeginChange(const SithThing* pThing);
void sithFastMount_EndChange(void);

// Added: a script started an animation on track trackNum of pThing; a negative number (none started)
// is fine. Inside a change it is the draw or put-away animation and gets faster. A change without an
// animation, such as after a thrown grenade, keeps its original mount time.
void J3DAPI sithFastMount_TrackStarted(SithThing* pThing, int trackNum);

// Added: put around the message of a pull or put marker. A Sleep the script does there belongs to
// the animation (the relics' hum starts that long after they are drawn), so it is shortened by the
// speed the track plays at.
void J3DAPI sithFastMount_BeginMarker(const SithThing* pThing, int trackNum);
void sithFastMount_EndMarker(void);
float J3DAPI sithFastMount_ScaleSleep(float secWait);

J3D_EXTERN_C_END
#endif // SITH_SITHFASTMOUNT_H
