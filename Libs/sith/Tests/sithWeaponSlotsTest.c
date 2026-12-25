// Added: the weapon wheel's two weapon slots: the twelve valid weapons, assign/move/toggle/
// replace rules, save restore validation, and the new-game inventory reset hook.
#include <unity_fixture.h>

#include <string.h>

#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithWeaponSlots.h>

TEST_GROUP(sithWeaponSlots);

TEST_SETUP(sithWeaponSlots)
{
    sithWeaponSlots_Reset();
}

TEST_TEAR_DOWN(sithWeaponSlots)
{
    sithWeaponSlots_Reset();
}

TEST(sithWeaponSlots, ResetFreesBothAndOnlyTheTwelveWheelWeaponsAreValid)
{
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_NUM));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, (int)sithWeaponSlots_Get((SithWeaponSlot)-1));

    for ( int weapon = (int)SITHWEAPON_FISTS; weapon <= (int)SITHWEAPON_SATCHEL; ++weapon )
    {
        TEST_ASSERT_TRUE(sithWeaponSlots_IsValidWeapon((SithWeaponId)weapon));
    }
    TEST_ASSERT_FALSE(sithWeaponSlots_IsValidWeapon(SITHWEAPON_NO_WEAPON));
    TEST_ASSERT_FALSE(sithWeaponSlots_IsValidWeapon(SITHWEAPON_ZIPPO));
    TEST_ASSERT_FALSE(sithWeaponSlots_IsValidWeapon(SITHWEAPON_IMP1));
    TEST_ASSERT_FALSE(sithWeaponSlots_IsValidWeapon(SITHWEAPON_COMFISTS));
    TEST_ASSERT_FALSE(sithWeaponSlots_IsValidWeapon(SITHWEAPON_CHALK));
    TEST_ASSERT_FALSE(sithWeaponSlots_IsValidWeapon(SITHWEAPON_MIRROR));
    TEST_ASSERT_FALSE(sithWeaponSlots_IsValidWeapon((SithWeaponId)255));
}

TEST(sithWeaponSlots, AssignMovesTogglesAndReplaces)
{
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    // The same weapon on this slot frees it.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));

    // Another weapon replaces the slot.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    // A weapon on the other slot moves here and frees the other slot.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_SHOTGUN);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    // And moving back frees the left slot.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    // Invalid weapons and slots change nothing.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_ZIPPO);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_NO_WEAPON);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_NUM, SITHWEAPON_PISTOL);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
}

TEST(sithWeaponSlots, RestoreValidatesIdsAndFreesDuplicateRight)
{
    sithWeaponSlots_Restore(SITHWEAPON_PISTOL, SITHWEAPON_SHOTGUN);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    sithWeaponSlots_Restore(SITHWEAPON_NO_WEAPON, SITHWEAPON_MAUSER);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    sithWeaponSlots_Restore((SithWeaponId)200, SITHWEAPON_ZIPPO);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    // The same id twice keeps the left slot and frees the right.
    sithWeaponSlots_Restore(SITHWEAPON_PISTOL, SITHWEAPON_PISTOL);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    sithWeaponSlots_Restore(SITHWEAPON_PISTOL, SITHWEAPON_ZIPPO);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
}

TEST(sithWeaponSlots, NewGameInventoryResetClearsSlotsButLevelChangeKeepsThem)
{
    SithThing thing;
    SithPlayer player;
    memset(&thing, 0, sizeof(thing));
    memset(&player, 0, sizeof(player));
    thing.type = SITH_THING_PLAYER;
    thing.thingInfo.actorInfo.pPlayer = &player;

    sithInventory_ResetGlobals();
    TEST_ASSERT_EQUAL_INT(1, sithInventory_g_bInitInventory);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);

    // A new game's inventory initialisation resets the slots once.
    sithInventory_ResetInventory(&thing);
    TEST_ASSERT_EQUAL_INT(0, sithInventory_g_bInitInventory);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    // A normal level change keeps them.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_MACHETE);
    sithInventory_ResetInventory(&thing);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MACHETE,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
}

TEST_GROUP_RUNNER(sithWeaponSlots)
{
    RUN_TEST_CASE(sithWeaponSlots, ResetFreesBothAndOnlyTheTwelveWheelWeaponsAreValid);
    RUN_TEST_CASE(sithWeaponSlots, AssignMovesTogglesAndReplaces);
    RUN_TEST_CASE(sithWeaponSlots, RestoreValidatesIdsAndFreesDuplicateRight);
    RUN_TEST_CASE(sithWeaponSlots, NewGameInventoryResetClearsSlotsButLevelChangeKeepsThem);
}
