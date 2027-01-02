// Added: shared fixture for the Faster moves tests, on top of the small world, the real input and the
// tick of sithAutoMoveTestSupport. It adds the crouch and ledge animations with the lengths and ways
// of the game's own ones, a ceiling, and a ledge of the level or of a thing.
#ifndef SITH_TESTS_SITHFASTERMOVESTESTSUPPORT_H
#define SITH_TESTS_SITHFASTERMOVESTESTSUPPORT_H

#include "sithAutoMoveTestSupport.h"

#include <sith/types.h>

#define SITHFASTERMOVESTEST_KEY_CROUCH STDKEY_C

// The game's animations: 30 frames a second, and the way the root goes until the last frame.
#define SITHFASTERMOVESTEST_DOWN_FRAMES  47
#define SITHFASTERMOVESTEST_UP_FRAMES    45
#define SITHFASTERMOVESTEST_CROUCH_WAY   0.045f
#define SITHFASTERMOVESTEST_STEP_FRAMES  45
#define SITHFASTERMOVESTEST_STEP_WAY     0.0642f
#define SITHFASTERMOVESTEST_PULLUP_FRAMES 77

// Ticks of 20 ms an animation of this many frames plays for; off is the original speed.
#define SITHFASTERMOVESTEST_TICKS(numFrames)     ((int)((float)(numFrames) / 30.0f / SITHAUTOMOVETEST_TICK))
#define SITHFASTERMOVESTEST_FASTTICKS(numFrames) ((int)((float)(numFrames) / 48.0f / SITHAUTOMOVETEST_TICK))

// A move may take this many ticks more or less than the numbers above: it starts and ends inside one.
#define SITHFASTERMOVESTEST_SLACK 2

// Starts with the option at its build default, on in a supported build.
void sithFasterMovesTest_Startup(void);
void sithFasterMovesTest_Shutdown(void);

// A ceiling at height z over the whole floor. Uses the wall's place in the world.
void sithFasterMovesTest_AddCeiling(float z);

// Lets Indy hang at x on a ledge across the way, whose top edge is at z 0.5 and goes from xMin to xMax.
void sithFasterMovesTest_HangOnSurface(float xMin, float xMax);
void sithFasterMovesTest_HangOnThing(float xMin, float xMax);

// Another ledge in the same wall, right above the one on the surface he hangs on. Its own top is out of his reach.
void sithFasterMovesTest_AddLedgeAbove(void);

// Takes the ledge flag from the ledge he hangs on, or gives it back.
void sithFasterMovesTest_SetLedge(bool bLedge);

// The running animation of this mode, or NULL.
rdPuppetTrack* sithFasterMovesTest_GetTrack(SithPuppetSubMode submode);
bool sithFasterMovesTest_IsMoving(void);

// Ticks until the running move has ended, or -1 after maxTicks.
int sithFasterMovesTest_Finish(int maxTicks);

// Presses the key for numTicks ticks and releases it in the next one.
void sithFasterMovesTest_Press(int keyId, int numTicks);

#endif // SITH_TESTS_SITHFASTERMOVESTESTSUPPORT_H
