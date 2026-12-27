// Added: the weapon wheel slots' and healing item choice's save game trailer; see
// sithGamesaveExtra.h and ADR-0050. The bytes are assembled and parsed explicitly in little
// endian, never by reading or writing a struct, so the layout does not depend on the compiler or
// the host.
#include "sithGamesaveExtra.h"

#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithWeaponSlots.h>
#include <sith/Main/sithMain.h>

#include <string.h>

#define SITHGAMESAVEEXTRA_VERSION 1u

static bool sithGamesaveExtra_ReadExact(tFileHandle fh, uint8_t* pDst, size_t size)
{
    return size == 0u || (sith_g_pHS->pFileRead(fh, pDst, size) == size);
}

static bool sithGamesaveExtra_WriteBytes(tFileHandle fh, const uint8_t* pBytes, size_t size)
{
    for ( size_t i = 0u; i < size; ++i )
    {
        if ( sith_g_pHS->pFileWrite(fh, &pBytes[i], 1u) != 1u )
        {
            return false;
        }
    }
    return true;
}

static bool sithGamesaveExtra_Skip(tFileHandle fh, uint32_t length)
{
    uint8_t aBuffer[64];
    while ( length > 0u )
    {
        const size_t chunk = length < sizeof(aBuffer) ? (size_t)length : sizeof(aBuffer);
        if ( !sithGamesaveExtra_ReadExact(fh, aBuffer, chunk) )
        {
            return false;
        }
        length -= (uint32_t)chunk;
    }
    return true;
}

static uint32_t sithGamesaveExtra_U16(const uint8_t* pBytes)
{
    return (uint32_t)pBytes[0] | ((uint32_t)pBytes[1] << 8);
}

static uint32_t sithGamesaveExtra_U32(const uint8_t* pBytes)
{
    return (uint32_t)pBytes[0] | ((uint32_t)pBytes[1] << 8)
        | ((uint32_t)pBytes[2] << 16) | ((uint32_t)pBytes[3] << 24);
}

int J3DAPI sithGamesaveExtra_Save(tFileHandle fh)
{
#ifdef J3D_QOL_IMPROVEMENTS
    const SithWeaponId left  = sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT);
    const SithWeaponId right = sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT);
    const bool bSlots = left != SITHWEAPON_NO_WEAPON || right != SITHWEAPON_NO_WEAPON;
    const int healthItem = sithHealthChoice_Get();
    const bool bHeal = healthItem != 0;
    if ( !bSlots && !bHeal )
    {
        return 0;
    }

    if ( !sith_g_pHS || !sith_g_pHS->pFileWrite )
    {
        return 1;
    }

    const uint8_t aHeader[] =
    {
        'J', '3', 'E', 'X',
        (uint8_t)SITHGAMESAVEEXTRA_VERSION, 0u,
        (uint8_t)((bSlots ? 1u : 0u) + (bHeal ? 1u : 0u)), 0u,
    };
    if ( !sithGamesaveExtra_WriteBytes(fh, aHeader, sizeof(aHeader)) )
    {
        return 1;
    }

    if ( bSlots )
    {
        static const uint8_t aSlotsHeader[] =
        {
            'W', 'S', 'L', 'T',
            2u, 0u, 0u, 0u, // block length 2
        };
        if ( !sithGamesaveExtra_WriteBytes(fh, aSlotsHeader, sizeof(aSlotsHeader)) )
        {
            return 1;
        }

        const uint8_t aSlots[2] =
        {
            (uint8_t)left,
            (uint8_t)right,
        };
        if ( !sithGamesaveExtra_WriteBytes(fh, aSlots, sizeof(aSlots)) )
        {
            return 1;
        }
    }

    if ( bHeal )
    {
        static const uint8_t aHealHeader[] =
        {
            'H', 'E', 'A', 'L',
            1u, 0u, 0u, 0u, // block length 1
        };
        if ( !sithGamesaveExtra_WriteBytes(fh, aHealHeader, sizeof(aHealHeader)) )
        {
            return 1;
        }

        const uint8_t health = (uint8_t)healthItem;
        if ( !sithGamesaveExtra_WriteBytes(fh, &health, 1u) )
        {
            return 1;
        }
    }
    return 0;
#else
    J3D_UNUSED(fh);
    return 0;
#endif
}

void J3DAPI sithGamesaveExtra_Restore(tFileHandle fh)
{
#ifdef J3D_QOL_IMPROVEMENTS
    sithWeaponSlots_Reset();
    sithHealthChoice_Reset();

    if ( !sith_g_pHS || !sith_g_pHS->pFileRead || !sith_g_pHS->pFileTell
        || !sith_g_pHS->pFileSeek )
    {
        return;
    }

    const int start = sith_g_pHS->pFileTell(fh);
    if ( start < 0 || sith_g_pHS->pFileSeek(fh, 0, 2) != 0 )
    {
        return;
    }
    const int end = sith_g_pHS->pFileTell(fh);
    if ( end < start || sith_g_pHS->pFileSeek(fh, start, 0) != 0 )
    {
        return;
    }

    size_t remaining = (size_t)(end - start);
    if ( remaining == 0u )
    {
        return; // an older save without a trailer
    }

    uint8_t aMagic[4] = { 0 };
    if ( remaining < sizeof(aMagic) )
    {
        if ( !sithGamesaveExtra_ReadExact(fh, aMagic, remaining) )
        {
            goto damaged;
        }
        // A cut short "J3EX" is a truncated trailer; other bytes are another magic.
        if ( memcmp(aMagic, "J3EX", remaining) != 0 )
        {
            return;
        }
        goto damaged;
    }

    if ( !sithGamesaveExtra_ReadExact(fh, aMagic, sizeof(aMagic)) )
    {
        goto damaged;
    }
    remaining -= sizeof(aMagic);
    if ( memcmp(aMagic, "J3EX", sizeof(aMagic)) != 0 )
    {
        return; // another magic: no trailer for us
    }

    if ( remaining < 4u )
    {
        goto damaged;
    }
    uint8_t aHeader[4];
    if ( !sithGamesaveExtra_ReadExact(fh, aHeader, sizeof(aHeader)) )
    {
        goto damaged;
    }
    remaining -= sizeof(aHeader);

    const uint32_t version    = sithGamesaveExtra_U16(&aHeader[0]);
    const uint32_t numBlocks  = sithGamesaveExtra_U16(&aHeader[2]);
    if ( version != SITHGAMESAVEEXTRA_VERSION || numBlocks > remaining / 8u )
    {
        goto damaged;
    }

    for ( uint32_t block = 0u; block < numBlocks; ++block )
    {
        if ( remaining < 8u )
        {
            goto damaged;
        }
        uint8_t aBlockHeader[8];
        if ( !sithGamesaveExtra_ReadExact(fh, aBlockHeader, sizeof(aBlockHeader)) )
        {
            goto damaged;
        }
        remaining -= sizeof(aBlockHeader);

        const uint32_t length = sithGamesaveExtra_U32(&aBlockHeader[4]);
        if ( length > remaining )
        {
            goto damaged;
        }

        if ( memcmp(aBlockHeader, "WSLT", 4u) == 0 )
        {
            if ( length != 2u )
            {
                goto damaged;
            }
            uint8_t aSlots[2];
            if ( !sithGamesaveExtra_ReadExact(fh, aSlots, sizeof(aSlots)) )
            {
                goto damaged;
            }
            remaining -= sizeof(aSlots);
            sithWeaponSlots_Restore((SithWeaponId)aSlots[0], (SithWeaponId)aSlots[1]);
        }
        else if ( memcmp(aBlockHeader, "HEAL", 4u) == 0 )
        {
            if ( length != 1u )
            {
                goto damaged;
            }
            uint8_t health;
            if ( !sithGamesaveExtra_ReadExact(fh, &health, 1u) )
            {
                goto damaged;
            }
            remaining -= 1u;
            sithHealthChoice_Restore((int)health);
        }
        else
        {
            if ( !sithGamesaveExtra_Skip(fh, length) )
            {
                goto damaged;
            }
            remaining -= length;
        }
    }

    if ( remaining != 0u )
    {
        goto damaged;
    }
    return;

damaged:
    sithWeaponSlots_Reset();
    sithHealthChoice_Reset();
    SITHLOG_WARNING("RESTORE: ignoring damaged savegame extra data.\n");
#else
    J3D_UNUSED(fh);
#endif
}
