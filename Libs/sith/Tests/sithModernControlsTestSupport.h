// Added: shared fixture for the Modern movement tests. It starts the real sithControl binding layer
// with the arrow-key bindings and a local player who stands on a floor and faces +Y, as the camera does.
#ifndef SITH_TESTS_SITHMODERNCONTROLSTESTSUPPORT_H
#define SITH_TESTS_SITHMODERNCONTROLSTESTSUPPORT_H

#include <sith/types.h>

// The player, camera, sector and puppet state the cases change directly. Startup resets the first three.
extern SithThing sithModernControlsTest_player;
extern SithCamera sithModernControlsTest_camera;
extern SithSector sithModernControlsTest_sector;
extern SithPuppetState sithModernControlsTest_puppetState;

void sithModernControlsTest_Startup(void);
void sithModernControlsTest_Shutdown(void);

// Queues a key change and reads the controls once.
void sithModernControlsTest_ReadKey(int keyId, int keyDown);

// The player's facing in degrees: 0 faces +Y and positive turns left; positive pitch looks up.
float sithModernControlsTest_PlayerYaw(void);
float sithModernControlsTest_PlayerPitch(void);

#endif // SITH_TESTS_SITHMODERNCONTROLSTESTSUPPORT_H
