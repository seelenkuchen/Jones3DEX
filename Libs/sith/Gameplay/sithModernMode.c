// Added: the Modern movement's classifier (ADR-0029): which control mode a move status gets.
#include "sithModernMode.h"

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithPlayerControls.h>

bool sithModernMode_IsSwimming(const SithThing* pPlayer)
{
    if ( pPlayer->moveStatus == SITHPLAYERMOVE_SWIMIDLE )
    {
        return true;
    }

    if ( (pPlayer->moveInfo.physics.flags & SITH_PF_ONWATERSURFACE) != 0 )
    {
        return true;
    }

    return pPlayer->pInSector
        && (pPlayer->pInSector->flags & (SITH_SECTOR_UNDERWATER | SITH_SECTOR_AETHERIUM)) != 0;
}

// Added: the Modern camera-relative states that move along the floor. Swimming and airborne
// states keep their momentum untouched.
bool sithModernMode_IsGroundStatus(SithThingMoveStatus moveStatus)
{
    return moveStatus == SITHPLAYERMOVE_WALKING
        || moveStatus == SITHPLAYERMOVE_RUNNING
        || moveStatus == SITHPLAYERMOVE_CRAWLIDLE;
}

static bool sithModernMode_IsNoneStatus(SithThingMoveStatus moveStatus)
{
    switch ( moveStatus )
    {
        case SITHPLAYERMOVE_JUMPFWD:
        case SITHPLAYERMOVE_JUMPUP:
        case SITHPLAYERMOVE_JUMP_READY:
        case SITHPLAYERMOVE_JUMPROLLFWD:
        case SITHPLAYERMOVE_JUMPROLLBACK:
        case SITHPLAYERMOVE_JUMPLEFT:
        case SITHPLAYERMOVE_JUMPRIGHT:
        case SITHPLAYERMOVE_JUMPBACK:
        case SITHPLAYERMOVE_LEAPFWD:
        case SITHPLAYERMOVE_FALLING:
        case SITHPLAYERMOVE_LAND:
        case SITHPLAYERMOVE_KNOCKEDOUT:
            return true;

        default:
            return false;
    }
}

static bool sithModernMode_IsOriginalCameraStatus(SithThingMoveStatus moveStatus)
{
    switch ( moveStatus )
    {
        case SITHPLAYERMOVE_HANGING:

        case SITHPLAYERMOVE_CLIMBIDLE:
        case SITHPLAYERMOVE_MOUNTING_WALL:
        case SITHPLAYERMOVE_CLIMBING_UP:
        case SITHPLAYERMOVE_CLIMBING_DOWN:
        case SITHPLAYERMOVE_CLIMBING_LEFT:
        case SITHPLAYERMOVE_CLIMBING_RIGHT:
        case SITHPLAYERMOVE_PULLINGUP:
        case SITHPLAYERMOVE_PULLINGUP_1M:
        case SITHPLAYERMOVE_CLIMB_DOWN_TO_MOUNT:
        case SITHPLAYERMOVE_CLIMB_TO_HANG:

        case SITHPLAYERMOVE_PUSHING:
        case SITHPLAYERMOVE_PULLING:
        case SITHPLAYERMOVE_PUSHPULL_READY:

        case SITHPLAYERMOVE_WHIPSWINGING:
        case SITHPLAYERMOVE_WHIPCLIMBIDLE:
        case SITHPLAYERMOVE_WHIPCLIMB_START:
        case SITHPLAYERMOVE_WHIP_UNK2:

        case SITHPLAYERMOVE_JEWELFLYING:
        case SITHPLAYERMOVE_JEWELFLYING_UNKN1:
        case SITHPLAYERMOVE_JEWELFLYING_UNKN2:

        case SITHPLAYERMOVE_SLIDING:
        case SITHPLAYERMOVE_SLIDEDOWNFORWARD:
        case SITHPLAYERMOVE_SLIDEDOWNBACK:

        case SITHPLAYERMOVE_JEEP_IMPACT:
        case SITHPLAYERMOVE_MINECAR_IDLE:
        case SITHPLAYERMOVE_JEEP_IDLE:
        case SITHPLAYERMOVE_RAFT_IDLE:
        case SITHPLAYERMOVE_RAFT_PADDLE_FORWARD_LEFT:
        case SITHPLAYERMOVE_RAFT_PADDLE_FORWARD_RIGHT:
        case SITHPLAYERMOVE_RAFT_TURN_LEFT:
        case SITHPLAYERMOVE_RAFT_TURN_RIGHT:
        case SITHPLAYERMOVE_RAFT_PADDLE_BACK_LEFT:
        case SITHPLAYERMOVE_RAFT_PADDLE_BACK_RIGHT:
        case SITHPLAYERMOVE_RAFT_STARTPADDLE_LEFT:
        case SITHPLAYERMOVE_RAFT_ENDPADDLE_LEFT:
        case SITHPLAYERMOVE_RAFT_ENDPADDLE_RIGHT:
        case SITHPLAYERMOVE_RAFT_STARTPADDLE_RIGHT:
        case SITHPLAYERMOVE_RAFT_PADDLERIGHT_STARTPADDLE_LEFT:
        case SITHPLAYERMOVE_RAFT_PADDLELEFT_STARTPADDLE_RIGHT:
        case SITHPLAYERMOVE_RAFT_DOCKING:
        case SITHPLAYERMOVE_MINECAR_BOARDING:
        case SITHPLAYERMOVE_MINECAR_UNBOARDING_LEFT:
        case SITHPLAYERMOVE_MINECAR_UNBOARDING_RIGHT:
        case SITHPLAYERMOVE_MINECAR_DUCKING:
        case SITHPLAYERMOVE_MINECAR_DUCKED:
        case SITHPLAYERMOVE_MINECAR_GETTING_UP:
        case SITHPLAYERMOVE_JEEP_BOARDING:
        case SITHPLAYERMOVE_RAFT_BOARDING:
        case SITHPLAYERMOVE_RAFT_UNBOARDING_LEFT:
        case SITHPLAYERMOVE_RAFT_UNBOARDING_RIGHT:
        case SITHPLAYERMOVE_RAFT_UNBOARD_START:
        case SITHPLAYERMOVE_JEEP_UNBOARDING:
            return true;

        default:
            return false;
    }
}

SithModernControlMode J3DAPI sithModernControls_GetMode(const SithThing* pPlayer)
{
    if ( !pPlayer )
    {
        return SITHMODERNCONTROL_MODE_NONE;
    }

    if ( pPlayer->thingInfo.actorInfo.bForceMovePlay
        || sithModernMode_IsNoneStatus(pPlayer->moveStatus) )
    {
        return SITHMODERNCONTROL_MODE_NONE;
    }

    // Added: the original tank-style states, plus any status while a vehicle is boarded, keep
    // the original camera and stick-relative movement.
    if ( sithModernMode_IsOriginalCameraStatus(pPlayer->moveStatus)
        || sithPlayerControls_GetVehicleBoardedThing() != NULL )
    {
        return SITHMODERNCONTROL_MODE_RELATIVE;
    }

    if ( sithModernMode_IsSwimming(pPlayer) )
    {
        // Added: on the surface the original thrust and ledge grab stay camera-relative. Below
        // it the stick steers in 3D and the original swim thrust comes from a JUMP override.
        if ( (pPlayer->moveInfo.physics.flags & SITH_PF_ONWATERSURFACE) != 0 )
        {
            return SITHMODERNCONTROL_MODE_CAMERA_RELATIVE;
        }

        return SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM;
    }

    // Added: everything else on a floor is camera-relative. An unrecognized airborne state
    // keeps the real keys; the free camera stays anchored for it too.
    if ( pPlayer->attach.flags == 0 )
    {
        return SITHMODERNCONTROL_MODE_NONE;
    }

    return SITHMODERNCONTROL_MODE_CAMERA_RELATIVE;
}

// Added: the transition skip applies only while the Enhanced movement translator runs, which is
// every QOL build; only the Retail profile keeps the original transitions.
bool J3DAPI sithModernControls_IsCameraRelative(const SithThing* pPlayer)
{
    if ( !sithControl_IsModernMovementEnabled() )
    {
        return false;
    }

    SithModernControlMode mode = sithModernControls_GetMode(pPlayer);
    return mode == SITHMODERNCONTROL_MODE_CAMERA_RELATIVE
        || mode == SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM;
}
