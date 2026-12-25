// Added: the weapon wheel's stack-count rule; see JonesWeaponWheelCount.h. It changes no state.
#include "JonesWeaponWheelCount.h"

int JonesWeaponWheelCount_Get(SithWeaponId weaponId, float amount, bool bFound, bool bElectricWhip)
{
    switch ( weaponId )
    {
        case SITHWEAPON_FISTS:
        case SITHWEAPON_MACHETE:
            return JONESWEAPONWHEEL_COUNT_NONE;

        case SITHWEAPON_WHIP:
            if ( !bElectricWhip )
            {
                return JONESWEAPONWHEEL_COUNT_NONE;
            }
            return amount > 0.0f ? (int)amount : 0;

        default:
            if ( amount > 1.0f )
            {
                return (int)amount;
            }
            if ( bFound && amount <= 0.0f )
            {
                return 0;
            }
            return JONESWEAPONWHEEL_COUNT_NONE;
    }
}
