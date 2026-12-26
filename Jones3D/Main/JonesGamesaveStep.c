// Added: one place for processing a save or restore inside the fixed-tick draw bracket.
#include "JonesGamesaveStep.h"

#include <Jones3D/Main/JonesFixedTick.h>
#include <sith/Dss/sithGamesave.h>

int JonesGamesaveStep_ProcessSave(void)
{
    // Fixed: end the drawn pose before sithGamesave_Process changes the simulation (a level-start
    // autosave's user0 runs the intro and enables Indy), then re-capture the fixed-tick snapshots,
    // even on failure, because user0 is sent either way. Without the sync the next drawn frame
    // restored the pre-intro flags and the intro waited for an actor that stayed disabled for ever
    // (GitHub #43).
    JonesFixedTick_EndDraw();
    const int result = sithGamesave_Process();
    JonesFixedTick_SyncToSimulation();
    return result;
}
