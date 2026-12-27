// Added: the Modern held quick-step and slow-walk tap state and tracking (ADR-0029, amendment
// 2026-12-27). The pure timing and latch live in sithModernStepHold; this module owns the
// tracked step, the quick-step push and the slow-walk tap start.
#ifndef SITH_SITHMODERNHELDSTEP_H
#define SITH_SITHMODERNHELDSTEP_H
#include <j3dcore/j3d.h>
#include <sith/types.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithModernSlowWalk.h>

J3D_EXTERN_C_START

// Added: drop or interrupt all held-step state (save, level change, cutscene, pause).
void J3DAPI sithModernHeldStep_Reset(void);
void J3DAPI sithModernHeldStep_Interrupt(void);
void J3DAPI sithModernHeldStep_InterruptQuickStep(void);

// Added: finish a timed step that has covered its distance and report a side step ending.
void sithModernHeldStep_UpdateTracked(SithThing* pPlayer);

// Added: one frame of held quick-step input.
typedef struct sSithModernHeldStepQuickInput
{
    SithThing* pPlayer;
    float secDeltaTime;
    bool bQuickStepHeld; // the physical modifier key is held
    bool bCameraRelative; // the translator is in a grounded camera-relative state
    bool bAboveRearm; // the input is at or above the re-arm magnitude
    SithModernStep step; // direction held now
} SithModernHeldStepQuickInput;

// Added: becomes true when this frame starts a quick-step (first or repeated).
bool sithModernHeldStep_UpdateQuickStep(const SithModernHeldStepQuickInput* pIn);
bool sithModernHeldStep_StartQuickStep(SithThing* pPlayer, SithModernStep step);

// Added: end the held state for a none/jump/forced state. Returns true when a running quick-step
// sidestep force move owns the frame.
bool sithModernHeldStep_HandleModeNone(SithThing* pPlayer, bool bQuickStepHeld,
    bool bSlowKeyHeld, float secDeltaTime);

// Added: one frame of slow-walk tap input.
typedef struct sSithModernHeldStepTapInput
{
    SithThing* pPlayer;
    float secDeltaTime;
    SithModernSlowWalk slowWalk;
    bool bShiftSlowWalk;
    bool bForwardKey;
    bool bBackKey;
} SithModernHeldStepTapInput;

// Added: returns the direction to start this frame, or NONE; updates the hold and sets
// *pbHandOver when a held tap hands over to the slow walk or backward walk this frame.
SithModernStep sithModernHeldStep_UpdateSlowTap(const SithModernHeldStepTapInput* pIn,
    bool* pbHandOver);
// Added: turns to the tap direction, starts its timed step and records the attempt. Returns true
// when the step started.
bool sithModernHeldStep_StartSlowTap(SithThing* pPlayer, SithModernStep step,
    float cameraYaw, SithModernOutput* pOut, float secDeltaTime);
// Added: drop the tap push without touching a running step (a swim state leaves the slow walk).
void sithModernHeldStep_ClearSlowTap(void);

J3D_EXTERN_C_END
#endif // SITH_SITHMODERNHELDSTEP_H
