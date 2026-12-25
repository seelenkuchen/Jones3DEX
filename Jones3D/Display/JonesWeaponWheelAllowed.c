// Added: the shared live-player and base allowed checks for the weapon wheel and assigned slots;
// see JonesWeaponWheelAllowed.h.
#include "JonesWeaponWheelAllowed.h"

#include <Jones3D/Display/JonesConsole.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Play/jonesCog.h>

#include <sith/Engine/sithCamera.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>

SithThing* JonesWeaponWheelAllowed_LivePlayer(void)
{
    SithThing* pThing = sithPlayer_g_pLocalPlayerThing;
    if ( !pThing
        || pThing->type != SITH_THING_PLAYER
        || !pThing->thingInfo.actorInfo.pPlayer
        || (pThing->flags & (SITH_TF_DYING | SITH_TF_DESTROYED)) != 0 )
    {
        return NULL;
    }

    return pThing;
}

bool JonesWeaponWheelAllowed_IsBaseAllowed(const SithThing* pThing)
{
    if ( !pThing )
    {
        return false;
    }

    if ( sithPlayerControls_g_bCutsceneMode
        || (sithCamera_g_stateFlags & SITHCAMERA_STATE_CUTSCENE) != 0 )
    {
        return false;
    }

    if ( JonesHud_IsOverlaySuppressedByMenu() || sithTime_IsPaused() )
    {
        return false;
    }

    if ( jonesCog_g_bShowHealthHUD == 0 )
    {
        return false;
    }

    if ( JonesConsole_g_bVisible )
    {
        return false;
    }

    if ( pThing->thingInfo.actorInfo.bControlsDisabled != 0
        || (pThing->thingInfo.actorInfo.flags & SITH_AF_CONTROLSDISABLED) != 0 )
    {
        return false;
    }

    return (pThing->moveInfo.physics.flags & (SITH_PF_JEEP | SITH_PF_RAFT | SITH_PF_MINECAR)) == 0;
}
