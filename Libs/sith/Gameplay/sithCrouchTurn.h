// Added: Faster moves, crouching down and standing up: both play faster, and another press of the
// crouch key turns a running move around. The same animation then plays backward from the current
// pose, and the move status says which way it goes: a "stand up" status with the crouch-down
// animation, or the other way round, is a turned move. The status decides what the original finish
// code restores, so the collision size, height and move mode always fit the final state.
#ifndef SITH_SITHCROUCHTURN_H
#define SITH_SITHCROUCHTURN_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: forgets the used key press. For a level or save load.
void sithCrouchTurn_Reset(void);

// Added: a crouch or stand-up move has just started with animation submode. Speeds it up and marks
// the key press as used. Does nothing while the option is off.
void J3DAPI sithCrouchTurn_Begin(SithThing* pThing, SithPuppetSubMode submode);

// Added: false while the crouch key is still held from the press that started or turned the last
// move, so holding it a little too long doesn't undo that move. Always true while the option is off.
bool sithCrouchTurn_IsKeyFree(void);

// Added: one tick of the crouch key. Call once per tick before the original move code reads it.
// Turning up needs the room that standing up from the crawl needs; without it Indy goes on down.
// Turning down is refused where the original wouldn't let him crouch: in shallow water or with a
// weapon in his hand.
void J3DAPI sithCrouchTurn_Update(SithThing* pThing);

// Added: lets the animation of a running move play in the direction its status says. Call right
// before the puppet's tracks advance. It reads only saved state, so a save made during a turned move
// goes on the right way.
void J3DAPI sithCrouchTurn_UpdateTrack(SithThing* pThing);

J3D_EXTERN_C_END
#endif // SITH_SITHCROUCHTURN_H
