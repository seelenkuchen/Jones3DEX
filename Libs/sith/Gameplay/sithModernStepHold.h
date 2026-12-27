// Added: the Modern step hold timing and latch shared by the held quick-step and the slow-walk
// tap (ADR-0029, amendment 2026-12-27). The decision is pure and works on the caller's state.
#ifndef SITH_SITHMODERNSTEPHOLD_H
#define SITH_SITHMODERNSTEPHOLD_H
#include <j3dcore/j3d.h>
#include <sith/types.h>
#include <sith/Gameplay/sithModernControls.h>

J3D_EXTERN_C_START

// Added: how long a direction and its modifier (or Shift) must stay held before the next step or
// the hand-over to the continuous slow walk.
#define SITHMODERNSTEPHOLD_HOLD_SECONDS 0.4f

// Added: one push's hold time and latch. A push starts its first step immediately; later steps
// wait for HOLD_SECONDS and a finished step.
typedef struct sSithModernStepHold
{
    float secHeld;       // seconds the current push has been held
    bool bLatched;       // this push already attempted its first step
    bool bRepeating;     // another step or walk hand-over may follow after the hold
    bool bBlocked;       // the last step was refused or ended blocked
    SithModernStep lastStep; // the step of the last attempt
} SithModernStepHold;

// Added: one frame of already-gathered state for the pure decision.
typedef struct sSithModernStepHoldInput
{
    SithModernStep step; // direction held now, NONE when none
    bool bStepRunning;   // a step is still running; it always finishes
    float secDeltaTime;
} SithModernStepHoldInput;

typedef enum eSithModernStepHoldAction
{
    SITHMODERNSTEPHOLD_NONE         = 0,
    SITHMODERNSTEPHOLD_START_FIRST  = 1, // a new push takes its first step now
    SITHMODERNSTEPHOLD_START_REPEAT = 2, // the hold is long enough and the last step ended
} SithModernStepHoldAction;

// Added: forget this push entirely (direction or modifier released, save, level change).
void sithModernStepHold_Clear(SithModernStepHold* pState);

// Added: end the repeat but keep the latch, so a held push does not start again by itself after
// a pause, menu, cutscene, weapon or jump state.
void sithModernStepHold_Interrupt(SithModernStepHold* pState);

// Added: record a step attempt. A refused attempt latches and blocks the push; a started attempt
// allows the repeated step once the hold is long enough.
void sithModernStepHold_NoteAttempt(SithModernStepHold* pState, SithModernStep step, bool bStarted);

// Added: the running step ended blocked or was refused; stop repeating this push until the
// direction changes or it is released.
void sithModernStepHold_NoteBlocked(SithModernStepHold* pState);

// Added: the pure per-frame hold update. It only reads its input and mutates the state.
SithModernStepHoldAction sithModernStepHold_Update(SithModernStepHold* pState,
    const SithModernStepHoldInput* pIn);

J3D_EXTERN_C_END
#endif // SITH_SITHMODERNSTEPHOLD_H
