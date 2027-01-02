#include "sithModernControls.h"
#include "sithModernClimbDown.h"
#include "sithModernCompute.h"
#include "sithModernFacing.h"
#include "sithModernLock.h"
#include "sithModernMode.h"

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithLadderGrab.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithModernSlowWalk.h>
#include <sith/Gameplay/sithModernHeldStep.h>

#include <rdroid/Math/rdMatrix.h>

#include <std/General/stdControl.h>
#include <std/General/stdMath.h>

#include <math.h>

// Added: the Modern control style's move translation (ADR-0029). The original movement code is
// left alone: this layer only sets the virtual keys it reads for the frame.

#define SITHMODERNCONTROL_STICK_RANGE         32767.0f
#define SITHMODERNCONTROL_STICK_DEADZONE      0.2f
#define SITHMODERNCONTROL_KEY_WALK_MAGNITUDE  0.5f
#define SITHMODERNCONTROL_KEY_RUN_MAGNITUDE   1.0f
#define SITHMODERNCONTROL_TURN_SNAP_ANGLE     100.0f  // snapped in one update instead of rotating
#define SITHMODERNCONTROL_QUICKSTEP_REARM     0.3f // the stick must fall below this to step again
#define SITHMODERNCONTROL_ACCEL_TIME          0.15f  // seconds from rest to the original target speed
#define SITHMODERNCONTROL_GROUND_THRUST_SCALE 0.30000001f // the player physics' ground thrust scale

// Added: one frame of the translator's keyboard keys. The direction keys are 0 or 1.
typedef struct sSithModernControlsKeys
{
    int bForward;
    int bBack;
    int bTurnLeft;
    int bTurnRight;
    int bLeft;
    int bRight;
    bool bRunKey;      // the real RUN binding
    bool bKeyboardRun; // the keys resolve to running
    bool bSlowWalkTap; // the Shift slow walk owns the tap steps
    float stickWay;    // the stick's raw way from its centre, 0 inside the dead zone
} SithModernControlsKeys;

// Added: this frame's forward ground move, for sithModernControls_GetMoveRequest.
static bool sithModernControls_bMoveRequest;
static SithModernMoveRequest sithModernControls_moveRequest;

static void sithModernControls_ApplyMovementKey(SithControlFunction functionId, const SithModernKey* pKey)
{
    sithControl_SuppressKey(functionId);
    sithControl_SetKeyOverride(functionId, pKey->bPressed ? 1 : 0, pKey->amount);
}

// Added: reads the left stick of joystick 0 and returns it as a camera-independent move vector.
static void sithModernControls_ReadStick(float* pX, float* pY, float* pMagnitude)
{
    float rawX = (float)stdControl_ReadAxisRaw(STDCONTROL_GET_JOYSTICK_AXIS_X(0));
    float rawY = (float)stdControl_ReadAxisRaw(STDCONTROL_GET_JOYSTICK_AXIS_Y(0));

    float x = STDMATH_CLAMP(rawX / SITHMODERNCONTROL_STICK_RANGE, -1.0f, 1.0f);
    float y = STDMATH_CLAMP(rawY / SITHMODERNCONTROL_STICK_RANGE, -1.0f, 1.0f);

    float magnitude = sqrtf(x * x + y * y);
    *pX          = 0.0f;
    *pY          = 0.0f;
    *pMagnitude  = 0.0f;

    if ( magnitude <= SITHMODERNCONTROL_STICK_DEADZONE )
    {
        return;
    }

    float scale = (magnitude - SITHMODERNCONTROL_STICK_DEADZONE) / (1.0f - SITHMODERNCONTROL_STICK_DEADZONE);
    scale = STDMATH_CLAMP(scale, 0.0f, 1.0f);

    // Added: stdControl reports Y down positive, so forward is -Y.
    *pX         = x / magnitude * scale;
    *pY         = -y / magnitude * scale;
    *pMagnitude = scale;
}

// Added: the view the move input is relative to, in degrees.
static void sithModernControls_GetCameraAngles(const SithThing* pPlayer, float playerYaw, float* pCameraYaw, float* pCameraPitch)
{
    float cameraYaw   = playerYaw;
    float cameraPitch = 0.0f;

    // Added: the free camera's orbit yaw and pitch are authoritative while it is active; the
    // camera orientation lags behind by the interpolation. Fall back to the orientation only
    // when the original camera owns the view.
    if ( sithModernCamera_IsActive(sithCamera_g_pCurCamera, pPlayer) )
    {
        cameraYaw   = sithModernCamera_GetYaw();
        cameraPitch = sithModernCamera_GetPitch();
    }
    else if ( sithCamera_g_pCurCamera )
    {
        rdVector3 cameraPYR;
        rdMatrix_ExtractAngles34(&sithCamera_g_pCurCamera->orient, &cameraPYR);
        cameraYaw   = sithModernFacing_GetYaw(&sithCamera_g_pCurCamera->orient);
        cameraPitch = cameraPYR.pitch;
    }

    *pCameraYaw   = cameraYaw;
    *pCameraPitch = cameraPitch;
}

// Added: a physical step key bound by an older Modern scheme counts only the press edge. The
// original sidestep force move starts once per press, but a held STPLEFT/STPRIGHT starts another
// step as soon as the previous one finishes. Suppressing the held key leaves the original move
// code and its alignment untouched.
static void sithModernControls_SuppressHeldStepKeys(bool bLocked)
{
    // Added: the lock uses the held sidestep, so quick-step's press-edge rule stays off for it.
    if ( bLocked )
    {
        return;
    }

    int pressed = 0;
    if ( sithControl_GetKey(SITHCONTROL_STPLEFT, &pressed) && !pressed )
    {
        sithControl_SuppressKey(SITHCONTROL_STPLEFT);
    }

    pressed = 0;
    if ( sithControl_GetKey(SITHCONTROL_STPRIGHT, &pressed) && !pressed )
    {
        sithControl_SuppressKey(SITHCONTROL_STPRIGHT);
    }
}

// Added: a Modern gamepad maps LT to target lock, but the jeep boost still reads the Run function
// (ACT1), which on foot comes from the stick. A boarded vehicle's LT is therefore the boost.
static bool sithModernControls_IsModernVehicleBoarded(void)
{
    return sithPlayerControls_GetVehicleBoardedThing() != NULL
        && sithControl_IsModernGamepadStyle();
}

// Added: one frame of the target lock key, or of the boost it is in a boarded vehicle.
static void sithModernControls_UpdateLockOrBoost(SithThing* pPlayer, SithModernControlMode mode, float cameraYaw, float secDeltaTime)
{
    // Added: a vehicle's LT trigger is its boost, not a lock: the jeep boost still reads ACT1,
    // which a Modern gamepad has no other key for. Reset the lock so no target is picked and the
    // camera is not snapped while driving. This runs before the mode-NONE return for a jeep in the
    // air. With LT released no override is set, so the real ACT1 bindings (keyboard) still work.
    if ( sithModernControls_IsModernVehicleBoarded() )
    {
        sithModernControls_ResetLock();
        if ( sithControl_GetKey(SITHCONTROL_TARGETLOCK, NULL) )
        {
            sithControl_SetKeyOverride(SITHCONTROL_ACT1, 1, 1.0f);
        }
    }
    else
    {
        // Added: the target lock is read in every move state; only camera-relative states apply it.
        sithModernLock_Update(pPlayer, mode, cameraYaw, secDeltaTime);
    }
}

// Added: one frame of a jump, fall or forced move. The real keys stay alone; only the held steps and
// the climb-down push end.
static void sithModernControls_UpdateModeNone(SithThing* pPlayer, bool bQuickStepHeld, bool bKeyboardModern, float secDeltaTime)
{
    const bool bSlowKeyHeld = sithControl_GetKey(SITHCONTROL_FORWARD, NULL) != 0
        || sithControl_GetKey(SITHCONTROL_BACK, NULL) != 0
        || (bKeyboardModern
            && (sithControl_GetKey(SITHCONTROL_LEFT, NULL) != 0
                || sithControl_GetKey(SITHCONTROL_RIGHT, NULL) != 0));
    sithModernHeldStep_HandleModeNone(pPlayer, bQuickStepHeld, bSlowKeyHeld, secDeltaTime);
    sithModernClimbDown_Reset();
}

// Added: reads the translator's movement and run keys.
static void sithModernControls_ReadKeys(SithModernControlMode mode, bool bKeyboardModern, SithModernControlsKeys* pKeys)
{
    pKeys->bForward   = sithControl_GetKey(SITHCONTROL_FORWARD, NULL) != 0;
    pKeys->bBack      = sithControl_GetKey(SITHCONTROL_BACK, NULL) != 0;
    pKeys->bTurnLeft  = sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL) != 0;
    pKeys->bTurnRight = sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL) != 0;
    pKeys->bLeft      = 0;
    pKeys->bRight     = 0;

    // Added: the Modern keyboard style adds the A/D sidestep bindings as lateral movement in the
    // camera-relative states. Classic keeps them as the original sidestep, and the tank-style states
    // keep their real meaning in both styles.
    if ( bKeyboardModern && mode != SITHMODERNCONTROL_MODE_RELATIVE )
    {
        pKeys->bLeft  = sithControl_GetKey(SITHCONTROL_LEFT, NULL) != 0;
        pKeys->bRight = sithControl_GetKey(SITHCONTROL_RIGHT, NULL) != 0;
    }

    bool bRunOption = (sithControl_g_controlOptions & 2) != 0;
    bool bRunKey    = sithControl_GetKey(SITHCONTROL_RUNFWD, NULL) != 0;
    bool bAct1      = sithControl_GetKey(SITHCONTROL_ACT1, NULL) != 0;

    pKeys->bRunKey      = bRunKey;
    pKeys->bKeyboardRun = bRunOption || bRunKey || bAct1;
    if ( bRunOption && bAct1 )
    {
        pKeys->bKeyboardRun = false;
    }
    pKeys->bSlowWalkTap = bRunOption && bAct1; // Added: the Shift slow walk owns the tap steps
}

// Added: reads the stick and resolves it against the movement keys. The stronger of the two owns the
// move vector; a tie goes to the stick.
static void sithModernControls_ReadMove(SithModernControlMode mode, bool bKeyboardModern, SithModernControlsKeys* pKeys, SithModernInput* pIn)
{
    float stickX = 0.0f;
    float stickY = 0.0f;
    float stickMagnitude = 0.0f;
    sithModernControls_ReadStick(&stickX, &stickY, &stickMagnitude);

    sithModernControls_ReadKeys(mode, bKeyboardModern, pKeys);
    pKeys->stickWay = stickMagnitude > 0.0f
        ? SITHMODERNCONTROL_STICK_DEADZONE + stickMagnitude * (1.0f - SITHMODERNCONTROL_STICK_DEADZONE)
        : 0.0f;

    float keyX = (float)((pKeys->bTurnRight + pKeys->bRight) - (pKeys->bTurnLeft + pKeys->bLeft));
    float keyY = (float)(pKeys->bForward - pKeys->bBack);
    float keyMagnitude = sqrtf(keyX * keyX + keyY * keyY);

    float keyXOut = 0.0f;
    float keyYOut = 0.0f;
    float keyOutMagnitude = 0.0f;
    if ( keyMagnitude > 0.0f )
    {
        keyOutMagnitude = pKeys->bKeyboardRun
            ? SITHMODERNCONTROL_KEY_RUN_MAGNITUDE
            : SITHMODERNCONTROL_KEY_WALK_MAGNITUDE;
        keyXOut = keyX / keyMagnitude * keyOutMagnitude;
        keyYOut = keyY / keyMagnitude * keyOutMagnitude;
    }

    pIn->bFromKeys = keyMagnitude > 0.0f && stickMagnitude < keyOutMagnitude;
    if ( stickMagnitude >= keyOutMagnitude )
    {
        pIn->x = stickX;
        pIn->y = stickY;
    }
    else
    {
        pIn->x = keyXOut;
        pIn->y = keyYOut;
    }
}

// Added: keeps the real A/D keys the translator took over off for this frame.
static void sithModernControls_SuppressLateralKeys(const SithModernControlsKeys* pKeys)
{
    if ( pKeys->bLeft )
    {
        sithControl_SuppressKey(SITHCONTROL_LEFT);
    }
    if ( pKeys->bRight )
    {
        sithControl_SuppressKey(SITHCONTROL_RIGHT);
    }
}

// Added: keeps every original movement key off for this frame.
static void sithModernControls_SuppressMovementKeys(void)
{
    sithControl_SuppressKey(SITHCONTROL_FORWARD);
    sithControl_SuppressKey(SITHCONTROL_BACK);
    sithControl_SuppressKey(SITHCONTROL_TURNLEFT);
    sithControl_SuppressKey(SITHCONTROL_TURNRIGHT);
    sithControl_SuppressKey(SITHCONTROL_RUNFWD);
    sithControl_SuppressKey(SITHCONTROL_ACT1);
    sithControl_SuppressKey(SITHCONTROL_STPLEFT);
    sithControl_SuppressKey(SITHCONTROL_STPRIGHT);
}

// Added: one frame of a timed step that owns movement.
static void sithModernControls_UpdateTimedStep(SithThing* pPlayer, const SithModernInput* pIn, float secDeltaTime)
{
    sithModernClimbDown_Reset();

    if ( pIn->bLocked && pIn->bHasLockTarget )
    {
        sithModernFacing_TurnToYaw(pPlayer, pIn->lockTargetYaw, secDeltaTime, /*bSnap=*/false);
    }

    if ( sithPlayerActions_IsBackpedalActive() )
    {
        bool bHeld = pIn->bLocked
            && !pIn->bQuickStepHeld
            && pIn->y < -SITHMODERNCONTROL_ZERO_EPSILON
            && -pIn->y >= fabsf(pIn->x);
        if ( !bHeld )
        {
            sithPlayerActions_StopTimedStep(pPlayer);
        }
    }

    sithModernControls_SuppressMovementKeys();
}

// Added: starts this frame's slow-walk step, quick-step or locked backpedal. Returns true when a step
// or a held quick-step modifier keeps the movement keys off. *pbSlowWalkWasStill becomes true when a
// backward slow walk found him standing and no timed step started for it.
static bool sithModernControls_StartSteps(SithThing* pPlayer, const SithModernInput* pIn, SithModernSlowWalk slowWalk,
    SithModernStep slowTapStart, SithModernOutput* pOut, float secDeltaTime, bool* pbSlowWalkWasStill)
{
    // Added: sideways and back slow-walk steps; forward stays the ordinary camera-relative walk.
    bool bSlowWalkWasStill = slowWalk == SITHMODERNSLOWWALK_BACK
        && pPlayer->moveStatus == SITHPLAYERMOVE_STILL;
    bool bSlowTapStarted = false;
    if ( slowTapStart != SITHMODERNSTEP_NONE )
    {
        bSlowTapStarted = sithModernHeldStep_StartSlowTap(
            pPlayer, slowTapStart, pIn->cameraYaw, pOut, secDeltaTime);
        if ( bSlowTapStarted )
        {
            bSlowWalkWasStill = false;
        }
    }

    const bool bSlowBackpedal = !bSlowTapStarted
        && sithModernSlowWalk_Apply(pPlayer, slowWalk, pIn->cameraYaw, pOut);

    // Added: one quick-step per press, or the repeated step once the hold is long enough. Left and
    // right drive the original sidestep keys for this frame; forward and back start the shared
    // timed step because neither has a key.
    if ( pOut->quickStep != SITHMODERNSTEP_NONE )
    {
        // Added: also hold the original sidestep key on the press frame. The direct action has
        // already started the force move, so the original still-state step guard skips it, while
        // the key keeps the edge visible to the original code and to tests.
        if ( pOut->quickStep == SITHMODERNSTEP_LEFT )
        {
            SithModernKey stepKey = { true, 1.0f };
            sithModernControls_ApplyMovementKey(SITHCONTROL_STPLEFT, &stepKey);
        }
        else if ( pOut->quickStep == SITHMODERNSTEP_RIGHT )
        {
            SithModernKey stepKey = { true, 1.0f };
            sithModernControls_ApplyMovementKey(SITHCONTROL_STPRIGHT, &stepKey);
        }

        sithModernHeldStep_StartQuickStep(pPlayer, pOut->quickStep);
    }

    // Added: a held backward stick while locked walks back continuously at the locked sidestep
    // ground speed. The shared timed step keeps the walk-back animation and ledge checks.
    bool bBackpedalStarted = false;
    if ( pOut->quickStep == SITHMODERNSTEP_NONE && pIn->bLocked && pOut->back.bPressed )
    {
        sithPlayerActions_StartBackpedal(pPlayer);
        bBackpedalStarted = sithPlayerActions_IsBackpedalActive();
    }

    *pbSlowWalkWasStill = bSlowWalkWasStill;
    return pIn->bQuickStepHeld || bBackpedalStarted || bSlowBackpedal || bSlowTapStarted;
}

// Added: hands the computed keys to the original movement code.
static void sithModernControls_ApplyKeys(const SithThing* pPlayer, SithModernControlMode mode, bool bStepActive, const SithModernOutput* pOut)
{
    if ( bStepActive )
    {
        // Added: a held quick-step, or a locked backpedal, never runs or walks.
        sithModernControls_SuppressMovementKeys();
    }
    else
    {
        sithModernControls_ApplyMovementKey(SITHCONTROL_FORWARD, &pOut->forward);
        sithModernControls_ApplyMovementKey(SITHCONTROL_BACK, &pOut->back);
        sithModernControls_ApplyMovementKey(SITHCONTROL_TURNLEFT, &pOut->turnLeft);
        sithModernControls_ApplyMovementKey(SITHCONTROL_TURNRIGHT, &pOut->turnRight);

        // Added: underwater the real RUN binding still starts the original swim boost, so the swim
        // mode does not turn the stick's magnitude into a virtual run key.
        if ( mode != SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM )
        {
            sithModernControls_ApplyMovementKey(SITHCONTROL_RUNFWD, &pOut->run);
        }

        // Added: only a lock's sideways stick holds a sidestep key, leaving the physical quick-step
        // key alone otherwise.
        if ( pOut->strafeLeft.bPressed )
        {
            sithModernControls_ApplyMovementKey(SITHCONTROL_STPLEFT, &pOut->strafeLeft);
        }
        else if ( pOut->strafeRight.bPressed )
        {
            sithModernControls_ApplyMovementKey(SITHCONTROL_STPRIGHT, &pOut->strafeRight);
        }
    }

    // Added: while Default to Run is on, the translator's walk/run decision owns ACT1 so the run
    // bit in sithPlayerControls cannot change it; swimming and vehicles keep the real key.
    if ( (sithControl_g_controlOptions & 2) != 0
        && mode != SITHMODERNCONTROL_MODE_NONE
        && !sithModernMode_IsSwimming(pPlayer)
        && sithPlayerControls_GetVehicleBoardedThing() == NULL )
    {
        sithControl_SetKeyOverride(SITHCONTROL_ACT1, pOut->run.bPressed ? 0 : 1, 1.0f);
    }

    // Added: underwater the original JUMP path is the swim thrust (and keeps its boost logic);
    // on the surface JUMP stays the real key and still grabs ledges.
    if ( pOut->swimForward.bPressed )
    {
        sithModernControls_ApplyMovementKey(SITHCONTROL_JUMP, &pOut->swimForward);
    }
}

// Added: turns Indy toward the computed heading and his ground momentum with him.
static void sithModernControls_ApplyFacing(SithThing* pPlayer, SithModernControlMode mode, const SithModernOutput* pOut,
    float playerYaw, bool bSlowWalkWasStill, float secDeltaTime)
{
    // Added: the facing turns directly toward the stick or lock heading before the original
    // movement code runs, so a direction change starts a run at once. From standing or for a
    // large change the facing snaps; smaller changes rotate at the Modern turn speed.
    if ( pOut->bTurnTowardTarget )
    {
        // Added: swimming steers both yaw and pitch smoothly and never snaps; the water momentum
        // stays untouched.
        if ( mode == SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM )
        {
            sithModernFacing_TurnToDirection(pPlayer, pOut->targetYaw, pOut->targetPitch, secDeltaTime);
        }
        else
        {
            float delta = fabsf(stdMath_NormalizeAngleAcute(pOut->targetYaw - sithModernFacing_GetYaw(&pPlayer->orient)));
            bool bSnap  = bSlowWalkWasStill
                || pPlayer->moveStatus == SITHPLAYERMOVE_STILL
                || delta > SITHMODERNCONTROL_TURN_SNAP_ANGLE;
            sithModernFacing_TurnToYaw(pPlayer, pOut->targetYaw, secDeltaTime, bSnap);

            // Added: the horizontal momentum turns with the facing, so a direction change bends
            // the path at once instead of letting the old velocity carry across it.
            if ( sithModernMode_IsGroundStatus(pPlayer->moveStatus) )
            {
                float yawDelta = stdMath_NormalizeAngleAcute(
                    sithModernFacing_GetYaw(&pPlayer->orient) - playerYaw);
                sithModernFacing_RotateVelocity(pPlayer, yawDelta);
            }
        }
    }
}

void J3DAPI sithModernControls_ReadTankKeys(SithModernTankKeys* pKeys)
{
    if ( !sithControl_IsModernMovementEnabled() )
    {
        *pKeys = (SithModernTankKeys){ sithControl_GetKey(SITHCONTROL_FORWARD, NULL), sithControl_GetKey(SITHCONTROL_BACK, NULL),
            sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL), sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL) };
        return;
    }

    SithModernControlsKeys keys = { 0 };
    SithModernInput in          = { 0 };
    in.mode = SITHMODERNCONTROL_MODE_RELATIVE;
    sithModernControls_ReadMove(in.mode, sithControl_IsModernKeyboardStyle(), &keys, &in);

    SithModernOutput out;
    sithModernControls_Compute(&in, &out);
    *pKeys = (SithModernTankKeys){ out.forward.bPressed, out.back.bPressed, out.turnLeft.bPressed, out.turnRight.bPressed };
}

void J3DAPI sithModernControls_ReadMoveInput(float* pX, float* pY)
{
    SithModernControlsKeys keys = { 0 };
    SithModernInput in          = { 0 };
    sithModernControls_ReadMove(SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, sithControl_IsModernKeyboardStyle(), &keys, &in);
    *pX = in.x;
    *pY = in.y;
}

bool sithModernControls_IsMoveInputHeld(void)
{
    float stickX, stickY, stickMagnitude;
    sithModernControls_ReadStick(&stickX, &stickY, &stickMagnitude);

    return stickMagnitude > 0.0f
        || sithControl_GetKey(SITHCONTROL_FORWARD, NULL)
        || sithControl_GetKey(SITHCONTROL_BACK, NULL)
        || sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL)
        || sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL)
        || (sithControl_IsModernKeyboardStyle()
            && (sithControl_GetKey(SITHCONTROL_LEFT, NULL) || sithControl_GetKey(SITHCONTROL_RIGHT, NULL)));
}

bool J3DAPI sithModernControls_GetMoveRequest(SithModernMoveRequest* pOut)
{
    if ( sithModernControls_bMoveRequest )
    {
        *pOut = sithModernControls_moveRequest;
    }

    return sithModernControls_bMoveRequest;
}

// Added: remembers where the input asks Indy to go when this frame moves him forward on the ground.
// Locked he keeps facing the target, so the heading comes from the input there.
static void sithModernControls_StoreMoveRequest(const SithThing* pPlayer, const SithModernInput* pIn,
    const SithModernControlsKeys* pKeys, const SithModernOutput* pOut)
{
    if ( pIn->mode != SITHMODERNCONTROL_MODE_CAMERA_RELATIVE
        || sithModernMode_IsSwimming(pPlayer)
        || !pOut->forward.bPressed )
    {
        return;
    }

    sithModernControls_bMoveRequest = true;
    sithModernControls_moveRequest.yaw = pIn->bLocked
        ? sithModernFacing_GetYaw(&pPlayer->orient) - STDMATH_TODEGREESF(atan2f(pIn->x, pIn->y))
        : pOut->targetYaw;
    sithModernControls_moveRequest.bFromStick     = pKeys->stickWay > 0.0f;
    sithModernControls_moveRequest.stickMagnitude = pKeys->stickWay;
    sithModernControls_moveRequest.inputX         = pIn->x;
    sithModernControls_moveRequest.inputY         = pIn->y;
}

void J3DAPI sithModernControls_Update(SithThing* pPlayer, float secDeltaTime)
{
    sithControl_ClearKeyOverrides();
    sithModernControls_bMoveRequest = false;

    if ( !sithControl_IsModernMovementEnabled()
        || !pPlayer
        || pPlayer != sithPlayer_g_pLocalPlayerThing
        || pPlayer->moveType != SITH_MT_PHYSICS )
    {
        sithModernHeldStep_Reset();
        sithModernClimbDown_Reset();
        sithModernControls_ResetLock();
        return;
    }

    // Added: a cutscene owns the player; the held step repeat ends and waits for a fresh push.
    if ( sithPlayerControls_g_bCutsceneMode )
    {
        sithPlayerActions_CancelTimedStep();
        sithModernHeldStep_Interrupt();
        sithModernClimbDown_Reset();
        return;
    }

    // Added: the styles select the camera and mouse extras only. Keyboard Classic is the keyboard
    // behaviour before this option existed: the same movement keys feed the camera-relative
    // translator, the camera has no mouse orbit and the mouse keeps the classic turn/walk bindings.
    // Keyboard Modern adds the A/D sidestep keys to the translator and lets the mouse orbit the free
    // camera. The translator itself runs in every QOL build; only Retail keeps the original tank.
    const bool bKeyboardModern = sithControl_IsModernKeyboardStyle();

    // Added: a paused game (the inventory or a pause menu) moves and turns nobody, as the original
    // player controls stop on the pause. The lock is kept for when the game resumes; the repeat
    // ends and the latch keeps a held quick-step from starting again by itself.
    if ( sithTime_IsPaused() )
    {
        sithModernHeldStep_InterruptQuickStep();
        return;
    }

    SithModernControlMode mode = sithModernControls_GetMode(pPlayer);

    int quickStepPressed = 0;
    bool bQuickStepHeld  = sithControl_GetKey(SITHCONTROL_QUICKSTEP, &quickStepPressed) != 0;

    float playerYaw   = sithModernFacing_GetYaw(&pPlayer->orient);
    float cameraYaw   = 0.0f;
    float cameraPitch = 0.0f;
    sithModernControls_GetCameraAngles(pPlayer, playerYaw, &cameraYaw, &cameraPitch);

    sithModernControls_UpdateLockOrBoost(pPlayer, mode, cameraYaw, secDeltaTime);

    // Added: a held physical sidestep key counts only its press edge, as before. The Modern and
    // Classic keyboard styles share this because the translator owns the movement in both.
    sithModernControls_SuppressHeldStepKeys(sithModernControls_IsLockActive());

    if ( mode == SITHMODERNCONTROL_MODE_NONE )
    {
        sithModernControls_UpdateModeNone(pPlayer, bQuickStepHeld, bKeyboardModern, secDeltaTime);
        return;
    }

    SithModernControlsKeys keys = { 0 };
    SithModernInput in          = { 0 };
    sithModernControls_ReadMove(mode, bKeyboardModern, &keys, &in);
    sithModernControls_SuppressLateralKeys(&keys);

    // Added: Auto-grab ladders; the input that walked him into the wall means up while it stays held
    if ( mode == SITHMODERNCONTROL_MODE_RELATIVE && sithLadderGrab_IsClimbUpHeld() )
    {
        sithModernControls_ReadMoveInput(&in.x, &in.y);
        in.y = sqrtf(in.x * in.x + in.y * in.y);
        in.x = 0.0f;
    }

    in.cameraYaw      = cameraYaw;
    in.cameraPitch    = cameraPitch;
    in.playerYaw      = playerYaw;
    in.mode           = mode;
    in.bRunKey        = keys.bRunKey;
    in.bLocked        = sithModernControls_IsLockActive();
    in.bHasLockTarget = sithModernControls_GetLockedTarget() != NULL;
    if ( in.bHasLockTarget )
    {
        in.lockTargetYaw = sithModernFacing_GetDirectionYaw(&pPlayer->pos,
            &sithModernControls_GetLockedTarget()->pos);
    }

    // Added: finish or report a tracked step before deciding whether a new one may start.
    sithModernHeldStep_UpdateTracked(pPlayer);

    // Added: quick-step is a grounded Modern action. A held modifier with no direction takes the
    // frame and suppresses normal movement; a direction past the threshold takes one step, and the
    // hold state allows the next step only after the step ended and the hold is long enough.
    float inMagnitude = sqrtf(in.x * in.x + in.y * in.y);
    in.bQuickStepHeld = bQuickStepHeld
        && mode == SITHMODERNCONTROL_MODE_CAMERA_RELATIVE
        && !sithModernMode_IsSwimming(pPlayer);

    SithModernHeldStepQuickInput quickIn;
    quickIn.pPlayer        = pPlayer;
    quickIn.secDeltaTime   = secDeltaTime;
    quickIn.bQuickStepHeld = bQuickStepHeld;
    quickIn.bCameraRelative = in.bQuickStepHeld;
    quickIn.bAboveRearm    = inMagnitude >= SITHMODERNCONTROL_QUICKSTEP_REARM;
    quickIn.step           = sithModernCompute_ResolveQuickStep(&in);
    in.bQuickStepAllowed   = sithModernHeldStep_UpdateQuickStep(&quickIn);

    // Added: the climb-down push only lives on the grounded camera-relative path.
    if ( mode != SITHMODERNCONTROL_MODE_CAMERA_RELATIVE
        || in.bLocked
        || sithModernMode_IsSwimming(pPlayer) )
    {
        sithModernClimbDown_Reset();
    }

    // Added: a neutral underwater input sets no overrides, so the real keys stay Classic.
    if ( mode == SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM
        && sqrtf(in.x * in.x + in.y * in.y) < SITHMODERNCONTROL_ZERO_EPSILON )
    {
        sithModernHeldStep_ClearSlowTap();
        return;
    }

    SithModernSlowWalk slowWalk = sithModernSlowWalk_Evaluate(pPlayer, mode, bKeyboardModern,
        in.bFromKeys, !keys.bKeyboardRun,
        in.bLocked, in.bQuickStepHeld, sithModernMode_IsSwimming(pPlayer),
        keys.bForward != 0, keys.bBack != 0, (keys.bTurnLeft || keys.bLeft) != 0, (keys.bTurnRight || keys.bRight) != 0);

    // Added: a W or S press in the slow walk from standing starts one timed step; held past the
    // hold time it goes over into the slow walk or the backward walk.
    SithModernHeldStepTapInput tapIn;
    tapIn.pPlayer        = pPlayer;
    tapIn.secDeltaTime   = secDeltaTime;
    tapIn.slowWalk       = slowWalk;
    tapIn.bShiftSlowWalk = keys.bSlowWalkTap;
    tapIn.bForwardKey    = keys.bForward != 0;
    tapIn.bBackKey       = keys.bBack != 0;
    bool bSlowTapHandOver = false;
    SithModernStep slowTapStart = sithModernHeldStep_UpdateSlowTap(&tapIn, &bSlowTapHandOver);
    if ( bSlowTapHandOver )
    {
        sithPlayerActions_HandOverTimedStep(pPlayer, slowWalk == SITHMODERNSLOWWALK_BACK);
    }

    // Added: a timed step owns movement until it finishes. Only the lock's facing and the held
    // locked backpedal are read; every movement key stays off, so no other move can interrupt.
    if ( !bSlowTapHandOver
        && !sithModernSlowWalk_HandleActive(slowWalk, in.bLocked, pPlayer)
        && sithPlayerActions_IsTimedStepActive() )
    {
        sithModernControls_UpdateTimedStep(pPlayer, &in, secDeltaTime);
        return;
    }

    SithModernOutput out;
    sithModernControls_Compute(&in, &out);

    // Added: a climb-down that starts owns the frame, before the facing turn and the movement keys.
    if ( sithModernClimbDown_Update(pPlayer, &in, inMagnitude, &out, secDeltaTime) )
    {
        return;
    }

    bool bSlowWalkWasStill = false;
    const bool bStepActive = sithModernControls_StartSteps(
        pPlayer, &in, slowWalk, slowTapStart, &out, secDeltaTime, &bSlowWalkWasStill);

    sithModernControls_ApplyKeys(pPlayer, mode, bStepActive, &out);
    sithModernControls_ApplyFacing(pPlayer, mode, &out, playerYaw, bSlowWalkWasStill, secDeltaTime);

    if ( !bStepActive )
    {
        sithModernControls_StoreMoveRequest(pPlayer, &in, &keys, &out);
    }
}

// Added: shorten the start of a Modern ground move to the original target speed without raising
// it. The original movement code has already set this frame's thrust; the steady speed of that
// thrust under the player physics' drag is the target, and the extra velocity is capped there.
void J3DAPI sithModernControls_ApplyGroundAcceleration(SithThing* pPlayer, float secDeltaTime)
{
    if ( !sithControl_IsModernMovementEnabled()
        || !pPlayer
        || pPlayer != sithPlayer_g_pLocalPlayerThing
        || pPlayer->moveType != SITH_MT_PHYSICS
        || !sithModernMode_IsGroundStatus(pPlayer->moveStatus)
        || secDeltaTime <= 0.0f )
    {
        return;
    }

    SithPhysicsInfo* pPhysics = &pPlayer->moveInfo.physics;
    if ( pPhysics->thrust.y == 0.0f )
    {
        return;
    }

    // Added: the ground move runs the surface-attached physics, which uses the surface drag and
    // the full attachment scale; a detached thing uses the air drag and the player ground scale.
    float drag;
    float thrustScale;
    if ( (pPlayer->attach.flags & (SITH_ATTACH_SURFACE | SITH_ATTACH_THINGFACE)) != 0 )
    {
        drag        = pPhysics->surfDrag;
        thrustScale = (pPhysics->flags & SITH_PF_CROUCHING) != 0 ? 0.80000001f : 1.0f;
    }
    else
    {
        drag        = pPhysics->airDrag;
        thrustScale = SITHMODERNCONTROL_GROUND_THRUST_SCALE;
    }

    if ( drag <= SITHMODERNCONTROL_ZERO_EPSILON )
    {
        return;
    }

    // Added: the local forward thrust reaches the world floor plane through the horizontal part
    // of the facing.
    float facingX = pPlayer->orient.lvec.x;
    float facingY = pPlayer->orient.lvec.y;
    float facingLength = sqrtf(facingX * facingX + facingY * facingY);
    if ( facingLength <= SITHMODERNCONTROL_ZERO_EPSILON )
    {
        return;
    }

    float targetSpeed = thrustScale * fabsf(pPhysics->thrust.y) * facingLength / drag;

    // Added: add velocity along the facing at a constant rate, capped at the target. The
    // original thrust then holds the target without ever passing it.
    float speed = sithModernFacing_GetHorizontalSpeed(&pPhysics->velocity);
    if ( speed >= targetSpeed )
    {
        return;
    }

    float acceleratedSpeed = speed + targetSpeed * secDeltaTime / SITHMODERNCONTROL_ACCEL_TIME;
    if ( acceleratedSpeed > targetSpeed )
    {
        acceleratedSpeed = targetSpeed;
    }

    float direction = pPhysics->thrust.y > 0.0f ? 1.0f : -1.0f;
    float extraSpeed = acceleratedSpeed - speed;

    pPhysics->velocity.x += facingX / facingLength * direction * extraSpeed;
    pPhysics->velocity.y += facingY / facingLength * direction * extraSpeed;
}
