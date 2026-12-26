// Added: the shared item-name key table; see JonesHudItemNames.h.
#include <Jones3D/Platform/Babylon/JonesHudItemNames.h>

#include <sith/types.h>

const char* JonesHudItemNames_GetKey(int inventoryId)
{
    switch ( inventoryId )
    {
        case SITHWEAPON_FISTS:      return "JONES_STR_INV_FISTS";
        case SITHWEAPON_WHIP:       return "JONES_STR_INV_WHIP";
        case SITHWEAPON_PISTOL:     return "JONES_STR_INV_REVOLVER";
        case SITHWEAPON_TOKAREV:    return "JONES_STR_INV_TOKEREV";
        case SITHWEAPON_MAUSER:     return "JONES_STR_INV_MAUSER";
        case SITHWEAPON_SIMONOV:    return "JONES_STR_INV_SIMONOV";
        case SITHWEAPON_MACHETE:    return "JONES_STR_INV_MACHETE";
        case SITHWEAPON_SUBMACHINE: return "JONES_STR_INV_PPSH41";
        case SITHWEAPON_SHOTGUN:    return "JONES_STR_INV_TOZ34";
        case SITHWEAPON_GRENADE:    return "JONES_STR_INV_GRENADE";
        case SITHWEAPON_SATCHEL:    return "JONES_STR_INV_SATCHEL";
        case SITHWEAPON_BAZOOKA:    return "JONES_STR_INV_BAZOOKA";
        case SITHWEAPON_ZIPPO:      return "JONES_STR_INV_LIGHTER";
        case 49:                    return "JONES_STR_INV_MEDICINE";
        case 48:                    return "JONES_STR_INV_1STAID";
        case 39:                    return "JONES_STR_INV_HERBSML";
        case 38:                    return "JONES_STR_INV_HERBLARGE";
        case 46:                    return "JONES_STR_INV_VENOM";
        default:                    return nullptr;
    }
}
