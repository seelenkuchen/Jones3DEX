#ifndef SITH_SITHMODERNCONTROLS_H
#define SITH_SITHMODERNCONTROLS_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: the Modern control style's camera-relative movement layer (ADR-0029). It turns the
// move input into the original movement keys once per frame, before sithPlayerControls_Process
// reads them.
typedef enum eSithModernControlMode
{
    SITHMODERNCONTROL_MODE_CAMERA_RELATIVE = 0,
    SITHMODERNCONTROL_MODE_RELATIVE        = 1,
    SITHMODERNCONTROL_MODE_NONE            = 2,
    SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM = 3, // Added: underwater, steered in 3D.
} SithModernControlMode;

// Added: the four original directions a Modern quick-step resolves to, relative to Indy.
typedef enum eSithModernStep
{
    SITHMODERNSTEP_NONE    = 0,
    SITHMODERNSTEP_FORWARD = 1,
    SITHMODERNSTEP_BACK    = 2,
    SITHMODERNSTEP_LEFT    = 3,
    SITHMODERNSTEP_RIGHT   = 4,
} SithModernStep;

// Added: the climb-down gestures the Modern movement recognises from standing on the ground.
typedef enum eSithModernClimbDown
{
    SITHMODERNCLIMBDOWN_NONE   = 0,
    SITHMODERNCLIMBDOWN_BEHIND = 1, // the original Back-from-still semantics
    SITHMODERNCLIMBDOWN_AHEAD  = 2, // push toward the drop from standing
} SithModernClimbDown;

// Added: the pure decision for the Modern climb-down step. headingDeltaDeg is the absolute angle
// between the requested heading and Indy's facing; secHeldAhead is how long the push toward the
// drop has been held from standing.
SithModernClimbDown sithModernControls_ClimbDownGesture(float headingDeltaDeg, bool bStill, bool bBackStep,
    float secHeldAhead);

// Added: true when a running push toward the drop is within the ahead cone on the ground. Unlike the
// standing push this needs no hold: the edge is checked every frame.
bool sithModernControls_ShouldCheckRunningEdge(float headingDeltaDeg, bool bRun, bool bOnGround);

// Added: the running edge's last-stretch decision. He keeps running while the push stays ahead on
// the ground and a ledge is still there one frame ahead; the band ending turns him around.
typedef enum eSithModernRunEdge
{
    SITHMODERNRUNEDGE_KEEP_RUNNING = 0,
    SITHMODERNRUNEDGE_CANCEL       = 1, // jump pressed, left the ground, or no longer running ahead
    SITHMODERNRUNEDGE_CLIMB        = 2, // no ledge next frame; turn around and run the climb-down
} SithModernRunEdge;

// Added: one frame of the running edge's last stretch. bRunAhead is the running push still within
// the ahead cone; bLedgeNextFrame is the predicted check one frame ahead.
SithModernRunEdge sithModernControls_RunEdgeStep(bool bJump, bool bRunAhead, bool bOnGround,
    bool bLedgeNextFrame);

// Added: one frame of already-gathered input. x is right and y is forward on screen, each -1..1.
typedef struct sSithModernInput
{
    float x;
    float y;
    float cameraYaw; // Degrees, 0 faces +Y and positive turns left.
    float cameraPitch; // Added: degrees, positive looks up.
    float playerYaw; // Degrees, in the same convention as cameraYaw.
    SithModernControlMode mode;
    bool bRunKey; // The real RUN binding, which keeps its Classic meaning.
    bool bLocked; // Added: target lock is held.
    bool bHasLockTarget; // Added: the lock has a live target.
    float lockTargetYaw; // Added: direction from Indy to the locked target, same convention.
    bool bFromKeys; // Added: the movement keys, not the stick, own the direction.
    bool bQuickStepHeld; // Added: the Modern quick-step modifier is held.
    bool bQuickStepAllowed; // Added: the press-edge rule allows a new step this frame.
} SithModernInput;

typedef struct sSithModernKey
{
    bool bPressed;
    float amount; // 0..1
} SithModernKey;

typedef struct sSithModernOutput
{
    SithModernKey forward;
    SithModernKey back;
    SithModernKey turnLeft;
    SithModernKey turnRight;
    SithModernKey run;
    SithModernKey strafeLeft; // Added: locked-sideways input, held as the original STPLEFT key.
    SithModernKey strafeRight; // Added: the same for STPRIGHT.
    SithModernKey swimForward; // Added: held as the original JUMP key, which swims underwater.
    SithModernStep quickStep; // Added: one quick-step direction for this press edge.
    bool bTurnTowardTarget; // Added: the caller rotates the player's facing to targetYaw.
    float targetYaw; // Added: desired facing in the same convention as cameraYaw.
    float targetPitch; // Added: desired swim pitch, positive is up.
} SithModernOutput;

// Added: the one classifier shared by movement and the free camera. Relative is the original
// tank-style set (climbing, pushing, vehicles, slides); None leaves the real keys alone; surface
// swimming is camera-relative, underwater swimming is camera-relative in 3D, and every other
// state on a floor is camera-relative.
SithModernControlMode J3DAPI sithModernControls_GetMode(const SithThing* pPlayer);

// Added: true when the Modern style owns this state, so the original stand/walk/run transition
// animations can be skipped and the move starts or stops at once.
bool J3DAPI sithModernControls_IsCameraRelative(const SithThing* pPlayer);

// Added: the pure decision. It computes the original movement keys from a move vector, the
// camera and player yaws and a mode, without touching the control system or a world.
void J3DAPI sithModernControls_Compute(const SithModernInput* pIn, SithModernOutput* pOut);

// Added: reads the move input and the player state, then sets this frame's virtual key
// overrides. Called at the start of sithPlayerControls_Process.
void J3DAPI sithModernControls_Update(SithThing* pPlayer, float secDeltaTime);

// Added: raises a Modern ground move's acceleration to its original target speed. Called after
// the original movement code sets this frame's thrust, before the physics step.
void J3DAPI sithModernControls_ApplyGroundAcceleration(SithThing* pPlayer, float secDeltaTime);

// Added: where this frame's movement input asks Indy to walk or run on the ground.
typedef struct sSithModernMoveRequest
{
    float yaw;            // Degrees, in the same convention as cameraYaw; not yet Indy's facing.
    bool bFromStick;      // The stick is out of its dead zone, also when its axes are bound as keys.
    float stickMagnitude; // The stick's raw way from its centre, 0..1; 0 for keys.
    float inputX;         // The input itself, before the camera turns it: right and
    float inputY;         // up, 0..1 long.
} SithModernMoveRequest;

// Added: true when the last sithModernControls_Update moved Indy forward on the ground, and then
// fills pOut. False for a neutral input, a step to the side or back, a quick-step, a climb-down,
// in water, in the tank-style states and when the translator is off.
bool J3DAPI sithModernControls_GetMoveRequest(SithModernMoveRequest* pOut);

// Added: the direction keys the tank-style states would get from the held input. Sets no virtual key.
// Call while the virtual keys are cleared, which they also are during a forced move.
typedef struct sSithModernTankKeys
{
    bool bForward;
    bool bBack;
    bool bTurnLeft;
    bool bTurnRight;
} SithModernTankKeys;

void J3DAPI sithModernControls_ReadTankKeys(SithModernTankKeys* pKeys);

// Added: true while any movement key or the stick is held. Call while the virtual keys are cleared.
bool sithModernControls_IsMoveInputHeld(void);

// Added: the held movement input as the ground movement reads it, whatever state Indy is in: right
// and up, 0..1 long, both 0 without one. Sets no virtual key. Call before this frame's virtual
// movement keys are set.
void J3DAPI sithModernControls_ReadMoveInput(float* pX, float* pY);

// Added: the target lock state (ADR-0029). GetLockedTarget stays valid for a held lock even in
// states that ignore movement; IsLockActive is false outside the camera-relative states.
SithThing* J3DAPI sithModernControls_GetLockedTarget(void);
bool J3DAPI sithModernControls_IsLockActive(void);
void J3DAPI sithModernControls_ResetLock(void);

// Added: if the free camera should ease toward a locked target this frame, write its yaw.
bool J3DAPI sithModernControls_GetLockCameraYaw(float* pYaw);

J3D_EXTERN_C_END
#endif // SITH_SITHMODERNCONTROLS_H
