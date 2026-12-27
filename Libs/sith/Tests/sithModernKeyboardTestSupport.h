// Added: shared fixture for the Modern keyboard movement tests in this directory. It starts the
// real sithControl binding layer over the scripted Null device with the Modern scheme's keys.
#ifndef SITH_TESTS_SITHMODERNKEYBOARDTESTSUPPORT_H
#define SITH_TESTS_SITHMODERNKEYBOARDTESTSUPPORT_H

#include <sith/types.h>

void sithModernKeyboardTest_Startup(void);
void sithModernKeyboardTest_Shutdown(void);
void sithModernKeyboardTest_ResetWorld(void);
void sithModernKeyboardTest_ReadKey(int keyId, int keyDown);
void sithModernKeyboardTest_SetStick(float x, float y);
void sithModernKeyboardTest_ResetStick(void);

SithThing* sithModernKeyboardTest_GetPlayer(void);
float sithModernKeyboardTest_GetPlayerYaw(void);

#endif // SITH_TESTS_SITHMODERNKEYBOARDTESTSUPPORT_H
