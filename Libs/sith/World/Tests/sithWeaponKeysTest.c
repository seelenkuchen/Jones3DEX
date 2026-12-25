// Added: the weapon select key's inverse mapping. Each of the twelve wheel weapons must have a
// WSELECT key and every WSELECT key must round trip through the two lookups.
#include <unity_fixture.h>

#include <sith/Devices/sithControl.h>
#include <std/General/stdUtil.h>
#include <sith/World/sithWeapon.h>

#include <stdio.h>

TEST_GROUP(sithWeaponKeys);

TEST_SETUP(sithWeaponKeys)
{
}

TEST_TEAR_DOWN(sithWeaponKeys)
{
}

TEST(sithWeaponKeys, EveryWheelWeaponRoundTripsThroughItsSelectKey)
{
    static const SithWeaponId aWeapons[] =
    {
        SITHWEAPON_WHIP,
        SITHWEAPON_PISTOL,
        SITHWEAPON_TOKAREV,
        SITHWEAPON_MAUSER,
        SITHWEAPON_SIMONOV,
        SITHWEAPON_SUBMACHINE,
        SITHWEAPON_SHOTGUN,
        SITHWEAPON_BAZOOKA,
        SITHWEAPON_GRENADE,
        SITHWEAPON_SATCHEL,
        SITHWEAPON_MACHETE,
        SITHWEAPON_FISTS,
    };

    for ( size_t i = 0; i < STD_ARRAYLEN(aWeapons); ++i )
    {
        const SithWeaponId weaponID = aWeapons[i];
        const int keyId = (int)sithWeapon_GetControlKeyForWeapon(weaponID);
        char aMessage[64];
        snprintf(aMessage, sizeof(aMessage), "weapon %d", (int)weaponID);
        TEST_ASSERT_TRUE_MESSAGE(keyId >= SITHCONTROL_WSELECT0 && keyId <= SITHCONTROL_WSELECT16,
            aMessage);
        TEST_ASSERT_EQUAL_INT_MESSAGE((int)weaponID,
            (int)sithWeapon_GetWeaponForControlKey((SithControlFunction)keyId), aMessage);
    }
}

TEST(sithWeaponKeys, EverySelectKeyRoundTripsThroughItsWeapon)
{
    for ( int keyId = SITHCONTROL_WSELECT0; keyId <= SITHCONTROL_WSELECT16; ++keyId )
    {
        const SithWeaponId weaponID = sithWeapon_GetWeaponForControlKey((SithControlFunction)keyId);
        char aMessage[64];
        snprintf(aMessage, sizeof(aMessage), "key %d", keyId);
        TEST_ASSERT_TRUE_MESSAGE(weaponID != SITHWEAPON_NO_WEAPON, aMessage);
        TEST_ASSERT_EQUAL_INT_MESSAGE(keyId,
            (int)sithWeapon_GetControlKeyForWeapon(weaponID), aMessage);
    }
}

TEST(sithWeaponKeys, WeaponsWithoutASelectKeyAnswerMinusOne)
{
    TEST_ASSERT_EQUAL_INT(-1, (int)sithWeapon_GetControlKeyForWeapon(SITHWEAPON_NO_WEAPON));
    TEST_ASSERT_EQUAL_INT(-1, (int)sithWeapon_GetControlKeyForWeapon(SITHWEAPON_ZIPPO));
    TEST_ASSERT_EQUAL_INT(-1, (int)sithWeapon_GetControlKeyForWeapon(SITHWEAPON_COMFISTS));
}

TEST_GROUP_RUNNER(sithWeaponKeys)
{
    RUN_TEST_CASE(sithWeaponKeys, EveryWheelWeaponRoundTripsThroughItsSelectKey);
    RUN_TEST_CASE(sithWeaponKeys, EverySelectKeyRoundTripsThroughItsWeapon);
    RUN_TEST_CASE(sithWeaponKeys, WeaponsWithoutASelectKeyAnswerMinusOne);
}
