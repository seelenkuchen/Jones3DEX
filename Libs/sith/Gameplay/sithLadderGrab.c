// Added: Auto-grab ladders; see sithLadderGrab.h.
#include "sithLadderGrab.h"

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithTime.h>

#include <rdroid/Math/rdVector.h>

#include <std/General/stdConfig.h>
#include <std/General/stdMath.h>

#include <math.h>

#if defined J3D_QOL_IMPROVEMENTS && !defined J3D_SPEEDRUN_BUILD
#define SITHLADDERGRAB_SUPPORTED 1
#else
#define SITHLADDERGRAB_SUPPORTED 0
#endif

#define SITHLADDERGRAB_STICK_FULL   0.95f        // part of the stick's way
#define SITHLADDERGRAB_SECKEYHOLD   0.2f
#define SITHLADDERGRAB_FACING_DOT   0.80000001f  // the Jump key's limit for Indy's facing
#define SITHLADDERGRAB_CLIMBUP_DOT  0.70710678f  // 45 degrees
#define SITHLADDERGRAB_EPSILON      0.0001f

static int sithLadderGrab_bEnabled = SITHLADDERGRAB_SUPPORTED;

static bool sithLadderGrab_bHolding;       // moving into a wall since the last tick
static float sithLadderGrab_secHeld;       // for this long
static bool sithLadderGrab_bCheckedFrame;  // the last tick got as far as the surface check
static bool sithLadderGrab_bLeftWall;      // he left a wall and the input hasn't let go since
static rdVector3 sithLadderGrab_leftDir;   // toward that wall
static bool sithLadderGrab_bClimbUp;       // the input of the grab is still held and climbs up
static float sithLadderGrab_climbUpX;      // its direction at the grab, right and up, not normalized
static float sithLadderGrab_climbUpY;

void sithLadderGrab_LoadConfig(void)
{
#if SITHLADDERGRAB_SUPPORTED
    sithLadderGrab_bEnabled = stdConfig_HasStarted()
        ? stdConfig_GetBool(SITHLADDERGRAB_CFG_GAMEPLAY_AUTOGRABLADDERS, true) != 0
        : 1;
#else
    sithLadderGrab_bEnabled = 0;
#endif
}

int sithLadderGrab_IsEnabled(void)
{
    return sithLadderGrab_bEnabled;
}

void J3DAPI sithLadderGrab_SetEnabled(int bEnabled)
{
#if SITHLADDERGRAB_SUPPORTED
    const int bNewValue = bEnabled != 0;
    if ( bNewValue == sithLadderGrab_bEnabled )
    {
        return;
    }

    sithLadderGrab_bEnabled = bNewValue;
    if ( stdConfig_HasStarted() )
    {
        (void)stdConfig_SetBool(SITHLADDERGRAB_CFG_GAMEPLAY_AUTOGRABLADDERS, bNewValue);
    }
#else
    J3D_UNUSED(bEnabled);
    sithLadderGrab_bEnabled = 0;
#endif
}

static void sithLadderGrab_ResetHold(void)
{
    sithLadderGrab_bHolding = false;
    sithLadderGrab_secHeld  = 0.0f;
}

void sithLadderGrab_Reset(void)
{
    sithLadderGrab_ResetHold();
    sithLadderGrab_bCheckedFrame = false;
    sithLadderGrab_bLeftWall     = false;
    rdVector_Zero3(&sithLadderGrab_leftDir);
    sithLadderGrab_bClimbUp = false;
    sithLadderGrab_climbUpX = 0.0f;
    sithLadderGrab_climbUpY = 0.0f;
}

// The input still points where it did at the grab. No input points nowhere.
static bool sithLadderGrab_IsClimbUpInputHeld(void)
{
    float x, y;
    sithModernControls_ReadMoveInput(&x, &y);

    const float dot     = x * sithLadderGrab_climbUpX + y * sithLadderGrab_climbUpY;
    const float lengths = sqrtf((x * x + y * y)
        * (sithLadderGrab_climbUpX * sithLadderGrab_climbUpX + sithLadderGrab_climbUpY * sithLadderGrab_climbUpY));
    return lengths > 0.0f && dot >= lengths * (SITHLADDERGRAB_CLIMBUP_DOT - SITHLADDERGRAB_EPSILON);
}

static bool sithLadderGrab_IsOnWall(const SithThing* pThing)
{
    if ( (pThing->attach.flags & SITH_ATTACH_CLIMBSURFACE) != 0 )
    {
        return true;
    }

    switch ( pThing->moveStatus )
    {
        case SITHPLAYERMOVE_CLIMBIDLE:
        case SITHPLAYERMOVE_MOUNTING_WALL:
        case SITHPLAYERMOVE_CLIMBING_UP:
        case SITHPLAYERMOVE_CLIMBING_DOWN:
        case SITHPLAYERMOVE_CLIMBING_LEFT:
        case SITHPLAYERMOVE_CLIMBING_RIGHT:
            return true;

        default:
            return false;
    }
}

void J3DAPI sithLadderGrab_BeginFrame(const SithThing* pThing)
{
    if ( !sithLadderGrab_bEnabled
        || pThing != sithPlayer_g_pLocalPlayerThing
        || (pThing->flags & SITH_TF_DYING) != 0 )
    {
        sithLadderGrab_Reset();
        return;
    }

    if ( !sithLadderGrab_bCheckedFrame )
    {
        sithLadderGrab_ResetHold();
    }
    sithLadderGrab_bCheckedFrame = false;

    const bool bOnWall      = sithLadderGrab_IsOnWall(pThing);
    sithLadderGrab_bClimbUp = sithLadderGrab_bClimbUp && bOnWall && sithLadderGrab_IsClimbUpInputHeld();

    if ( bOnWall )
    {
        // He faces the wall while he climbs it.
        sithLadderGrab_bLeftWall  = true;
        sithLadderGrab_leftDir    = pThing->orient.lvec;
        sithLadderGrab_leftDir.z  = 0.0f;
        rdVector_Normalize3Acc(&sithLadderGrab_leftDir);
    }
    else if ( sithLadderGrab_bLeftWall && !sithModernControls_IsMoveInputHeld() )
    {
        sithLadderGrab_bLeftWall = false;
    }
}

// The floor direction of the movement input. False without an input that moves Indy forward.
static bool sithLadderGrab_GetRequest(SithModernMoveRequest* pRequest, rdVector3* pDir)
{
    if ( !sithModernControls_GetMoveRequest(pRequest) )
    {
        return false;
    }

    float sinYaw, cosYaw;
    stdMath_SinCos(pRequest->yaw, &sinYaw, &cosYaw);
    pDir->x = -sinYaw;
    pDir->y = cosYaw;
    pDir->z = 0.0f;
    return true;
}

bool J3DAPI sithLadderGrab_WantsWall(const SithThing* pThing)
{
    if ( !sithLadderGrab_bEnabled || pThing != sithPlayer_g_pLocalPlayerThing )
    {
        return false;
    }

    SithModernMoveRequest request;
    rdVector3 dir;
    if ( !sithLadderGrab_GetRequest(&request, &dir) )
    {
        return false;
    }

    // A direction away from the wall he left counts like letting go.
    if ( sithLadderGrab_bLeftWall && rdVector_Dot3(&dir, &sithLadderGrab_leftDir) <= 0.0f )
    {
        sithLadderGrab_bLeftWall = false;
    }

    if ( sithLadderGrab_bLeftWall
        || (request.bFromStick && request.stickMagnitude < SITHLADDERGRAB_STICK_FULL - SITHLADDERGRAB_EPSILON) )
    {
        return false;
    }

    if ( pThing->moveStatus != SITHPLAYERMOVE_STILL
        && pThing->moveStatus != SITHPLAYERMOVE_WALKING
        && pThing->moveStatus != SITHPLAYERMOVE_RUNNING )
    {
        return false;
    }

    if ( (pThing->attach.flags & (SITH_ATTACH_SURFACE | SITH_ATTACH_THINGFACE)) == 0
        || pThing->thingInfo.actorInfo.bControlsDisabled
        || pThing->thingInfo.actorInfo.bForceMovePlay
        || (pThing->thingInfo.actorInfo.flags & (SITH_AF_CONTROLSDISABLED | SITH_AF_IMMOBILE)) != 0
        || sithPlayerActions_IsTimedStepActive() )
    {
        return false;
    }

    // Jump, Activate, Crouch and the roll key have their own moves here.
    return !sithControl_GetKey(SITHCONTROL_JUMP, NULL)
        && !sithControl_GetKey(SITHCONTROL_ACT2, NULL)
        && !sithControl_GetKey(SITHCONTROL_ACT3, NULL)
        && !sithControl_GetKey(SITHCONTROL_CRAWLTOGGLE, NULL);
}

bool J3DAPI sithLadderGrab_ShouldGrab(const SithSurface* pSurf, float secDeltaTime)
{
    SithModernMoveRequest request;
    rdVector3 dir;
    if ( !pSurf || !sithLadderGrab_GetRequest(&request, &dir) )
    {
        return false;
    }

    rdVector3 wallDir = RDVECTOR_NEG3(pSurf->face.normal);
    wallDir.z = 0.0f;
    rdVector_Normalize3Acc(&wallDir);
    if ( rdVector_Dot3(&dir, &wallDir) <= SITHLADDERGRAB_FACING_DOT )
    {
        return false;
    }

    if ( request.bFromStick )
    {
        return true;
    }

    // The next tick counts on from here; every other way through the tick starts over.
    sithLadderGrab_bCheckedFrame = true;
    if ( !sithLadderGrab_bHolding )
    {
        sithLadderGrab_bHolding = true;
        sithLadderGrab_secHeld  = 0.0f;
        return false;
    }

    sithLadderGrab_secHeld += secDeltaTime;
    return sithLadderGrab_secHeld >= SITHLADDERGRAB_SECKEYHOLD - SITHLADDERGRAB_EPSILON;
}

void sithLadderGrab_StartClimbUp(void)
{
    SithModernMoveRequest request;
    if ( sithModernControls_GetMoveRequest(&request) )
    {
        sithLadderGrab_bClimbUp = true;
        sithLadderGrab_climbUpX = request.inputX;
        sithLadderGrab_climbUpY = request.inputY;
    }
}

bool sithLadderGrab_IsClimbUpHeld(void)
{
    return sithLadderGrab_bClimbUp;
}
