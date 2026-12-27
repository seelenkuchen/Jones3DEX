// Added: the Modern keyboard style's slow-walk steps (ADR-0029, amendment 2026-12-27). While the
// movement keys resolve to walking, sideways steps use the original sidestep and back walks
// backwards with the walk-back animation.
#ifndef SITH_SITHMODERNSLOWWALK_H
#define SITH_SITHMODERNSLOWWALK_H
#include <j3dcore/j3d.h>
#include <sith/types.h>
#include <sith/Gameplay/sithModernControls.h>

J3D_EXTERN_C_START

// Added: the slow-walk result. FORWARD keeps today's behaviour; sideways and back replace it.
typedef enum eSithModernSlowWalk
{
    SITHMODERNSLOWWALK_NONE          = 0,
    SITHMODERNSLOWWALK_FORWARD       = 1,
    SITHMODERNSLOWWALK_SIDEWAYS_LEFT  = 2,
    SITHMODERNSLOWWALK_SIDEWAYS_RIGHT = 3,
    SITHMODERNSLOWWALK_BACK          = 4,
} SithModernSlowWalk;

// Added: one frame of already-gathered state for the pure slow-walk decision.
typedef struct sSithModernSlowWalkInput
{
    bool bModernKeyboard;
    bool bGroundedCameraRelative;
    bool bFromKeys; // the movement keys, not the stick, own the direction
    bool bWalking; // the keys resolve to walking
    bool bLocked;
    bool bQuickStepHeld;
    bool bSwimming;
    bool bCrawling;
    bool bVehicle;
    bool bForward;
    bool bBack;
    bool bLeft;
    bool bRight;
} SithModernSlowWalkInput;

// Added: the pure decision. It only reads its input and names the step rule to use this frame.
SithModernSlowWalk sithModernSlowWalk_Decide(const SithModernSlowWalkInput* pIn);

// Added: builds the decision input from the translator's gathered state and the player.
SithModernSlowWalk sithModernSlowWalk_Evaluate(const SithThing* pPlayer, SithModernControlMode mode,
    bool bModernKeyboard, bool bFromKeys, bool bWalking, bool bLocked, bool bQuickStepHeld,
    bool bSwimming, bool bForward, bool bBack, bool bLeft, bool bRight);

// Added: handles a slow-walk continuous backpedal while a timed step is active. Returns true when
// this module owned the step: either it kept walking back or it stopped the walk on a change.
bool sithModernSlowWalk_HandleActive(SithModernSlowWalk decision, bool bLocked, SithThing* pPlayer);

// Added: turns the computed movement output into the slow-walk step and starts the backpedal when
// needed. Returns true while the continuous backpedal owns movement this frame.
bool sithModernSlowWalk_Apply(SithThing* pPlayer, SithModernSlowWalk decision, float cameraYaw,
    SithModernOutput* pOut);

J3D_EXTERN_C_END
#endif // SITH_SITHMODERNSLOWWALK_H
