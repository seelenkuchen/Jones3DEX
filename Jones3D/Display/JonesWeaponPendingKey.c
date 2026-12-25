// Added: the waiting weapon select press shared by the weapon wheel and the assigned slots; see
// JonesWeaponPendingKey.h.
#include "JonesWeaponPendingKey.h"

#include <sith/Gameplay/sithTime.h>

#define JONESWEAPONPENDINGKEY_SECONDS 1.0f

static bool JonesWeaponPendingKey_bPending;
static SithControlFunction JonesWeaponPendingKey_key;
static float JonesWeaponPendingKey_secDeadline;

void JonesWeaponPendingKey_Clear(void)
{
    JonesWeaponPendingKey_bPending      = false;
    JonesWeaponPendingKey_key           = (SithControlFunction)0;
    JonesWeaponPendingKey_secDeadline   = 0.0f;
}

void JonesWeaponPendingKey_Submit(SithControlFunction keyId, bool bWeaponsUsable)
{
    if ( (int)keyId < 0 )
    {
        return;
    }

    if ( bWeaponsUsable )
    {
        JonesWeaponPendingKey_Clear();
        sithControl_QueueKeyPress(keyId);
        return;
    }

    JonesWeaponPendingKey_bPending    = true;
    JonesWeaponPendingKey_key         = keyId;
    JonesWeaponPendingKey_secDeadline = sithTime_g_secGameTime
        + JONESWEAPONPENDINGKEY_SECONDS;
}

void JonesWeaponPendingKey_Update(bool bAllowed, bool bFocused, bool bWeaponsUsable)
{
    if ( !JonesWeaponPendingKey_bPending )
    {
        return;
    }

    if ( !bAllowed
        || !bFocused
        || sithTime_g_secGameTime >= JonesWeaponPendingKey_secDeadline )
    {
        JonesWeaponPendingKey_Clear();
    }
    else if ( bWeaponsUsable )
    {
        sithControl_QueueKeyPress(JonesWeaponPendingKey_key);
        JonesWeaponPendingKey_Clear();
    }
}
