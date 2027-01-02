// Added: the Modern target lock (ADR-0029): the held key, the locked target and when it is lost.
#include "sithModernLock.h"
#include "sithModernFacing.h"

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>

#define SITHMODERNCONTROL_LOCK_LOST_SECONDS 0.5f

static SithThing* sithModernLock_pTarget;
static bool sithModernLock_bHeld;
static bool sithModernLock_bActive;
static bool sithModernLock_bWasHeld;
static float sithModernLock_secLost;

void J3DAPI sithModernControls_ResetLock(void)
{
    sithModernLock_pTarget  = NULL;
    sithModernLock_bHeld    = false;
    sithModernLock_bActive  = false;
    sithModernLock_bWasHeld = false;
    sithModernLock_secLost  = 0.0f;
}

SithThing* J3DAPI sithModernControls_GetLockedTarget(void)
{
    return sithModernLock_pTarget;
}

bool J3DAPI sithModernControls_IsLockActive(void)
{
    return sithModernLock_bHeld && sithModernLock_bActive;
}

bool J3DAPI sithModernControls_GetLockCameraYaw(float* pYaw)
{
    if ( !pYaw || !sithModernControls_IsLockActive() || !sithModernLock_pTarget )
    {
        return false;
    }

    SithThing* pPlayer = sithPlayer_g_pLocalPlayerThing;
    if ( !pPlayer )
    {
        return false;
    }

    *pYaw = sithModernFacing_GetDirectionYaw(&pPlayer->pos, &sithModernLock_pTarget->pos);
    return true;
}

// Added: acquire on the press edge, then keep or drop the target. Other move states keep the
// lock but do not apply it; returning to a camera-relative state resumes the lock.
void sithModernLock_Update(SithThing* pPlayer, SithModernControlMode mode, float cameraYaw, float secDeltaTime)
{
    if ( secDeltaTime < 0.0f )
    {
        secDeltaTime = 0.0f;
    }

    int pressed = 0;
    bool bHeld  = sithControl_GetKey(SITHCONTROL_TARGETLOCK, &pressed) != 0;

    if ( !bHeld )
    {
        sithModernControls_ResetLock();
        return;
    }

    if ( !sithModernLock_bWasHeld )
    {
        sithModernLock_pTarget = sithPlayerControls_FindLockTarget(pPlayer, cameraYaw);
        sithModernLock_secLost = 0.0f;

        // Added: with no target, center the free camera forward for this press.
        if ( mode == SITHMODERNCONTROL_MODE_CAMERA_RELATIVE && !sithModernLock_pTarget )
        {
            sithModernCamera_SnapTo(sithModernFacing_GetYaw(&pPlayer->orient));
        }
    }

    sithModernLock_bHeld    = true;
    sithModernLock_bWasHeld = true;

    if ( sithModernLock_pTarget )
    {
        if ( !sithPlayerControls_IsLockTargetAlive(sithModernLock_pTarget) )
        {
            sithModernLock_pTarget = NULL;
            sithModernLock_secLost = 0.0f;
        }
        else if ( !sithPlayerControls_IsLockTargetVisible(pPlayer, sithModernLock_pTarget) )
        {
            sithModernLock_secLost += secDeltaTime;
            if ( sithModernLock_secLost > SITHMODERNCONTROL_LOCK_LOST_SECONDS )
            {
                sithModernLock_pTarget = NULL;
                sithModernLock_secLost = 0.0f;
            }
        }
        else
        {
            sithModernLock_secLost = 0.0f;
        }
    }

    sithModernLock_bActive = (mode == SITHMODERNCONTROL_MODE_CAMERA_RELATIVE);
}
