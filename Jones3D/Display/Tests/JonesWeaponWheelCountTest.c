// Added: the weapon wheel's stack-count rule. The pure function is compiled directly, so every
// weapon, the electric whip and the found-at-zero case are checked without a game world.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesWeaponWheelCount.h>

#include <std/General/stdUtil.h>

TEST_GROUP(JonesWeaponWheelCount);

static const SithWeaponId JonesWeaponWheelCountTest_aWeapons[] = {
    SITHWEAPON_FISTS,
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
};

TEST_SETUP(JonesWeaponWheelCount)
{
}

TEST_TEAR_DOWN(JonesWeaponWheelCount)
{
}

TEST(JonesWeaponWheelCount, FistsAndMacheteNeverShowACount)
{
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE,
        JonesWeaponWheelCount_Get(SITHWEAPON_FISTS, 0.0f, true, true));
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE,
        JonesWeaponWheelCount_Get(SITHWEAPON_FISTS, 5.0f, true, false));
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE,
        JonesWeaponWheelCount_Get(SITHWEAPON_MACHETE, 0.0f, true, true));
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE,
        JonesWeaponWheelCount_Get(SITHWEAPON_MACHETE, 3.0f, true, false));
}

TEST(JonesWeaponWheelCount, WhipShowsItsAmountOnlyAsTheElectricWhip)
{
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE,
        JonesWeaponWheelCount_Get(SITHWEAPON_WHIP, 4.0f, true, false));
    TEST_ASSERT_EQUAL_INT(1,
        JonesWeaponWheelCount_Get(SITHWEAPON_WHIP, 1.0f, true, true));
    TEST_ASSERT_EQUAL_INT(7,
        JonesWeaponWheelCount_Get(SITHWEAPON_WHIP, 7.0f, true, true));
    TEST_ASSERT_EQUAL_INT(0,
        JonesWeaponWheelCount_Get(SITHWEAPON_WHIP, 0.0f, true, true));
    TEST_ASSERT_EQUAL_INT(0,
        JonesWeaponWheelCount_Get(SITHWEAPON_WHIP, -1.0f, false, true));
}

TEST(JonesWeaponWheelCount, OthersShowAboveOneAndFoundAtZero)
{
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesWeaponWheelCountTest_aWeapons); ++i )
    {
        const SithWeaponId weaponId = JonesWeaponWheelCountTest_aWeapons[i];
        if ( weaponId == SITHWEAPON_FISTS || weaponId == SITHWEAPON_MACHETE
            || weaponId == SITHWEAPON_WHIP )
        {
            continue;
        }

        TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE,
            JonesWeaponWheelCount_Get(weaponId, 0.0f, false, false));
        TEST_ASSERT_EQUAL_INT(0,
            JonesWeaponWheelCount_Get(weaponId, 0.0f, true, false));
        TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE,
            JonesWeaponWheelCount_Get(weaponId, 1.0f, true, false));
        TEST_ASSERT_EQUAL_INT(2,
            JonesWeaponWheelCount_Get(weaponId, 2.0f, true, false));
        TEST_ASSERT_EQUAL_INT(12,
            JonesWeaponWheelCount_Get(weaponId, 12.0f, false, true));
        TEST_ASSERT_EQUAL_INT(0,
            JonesWeaponWheelCount_Get(weaponId, -2.0f, true, false));
    }
}

TEST_GROUP_RUNNER(JonesWeaponWheelCount)
{
    RUN_TEST_CASE(JonesWeaponWheelCount, FistsAndMacheteNeverShowACount);
    RUN_TEST_CASE(JonesWeaponWheelCount, WhipShowsItsAmountOnlyAsTheElectricWhip);
    RUN_TEST_CASE(JonesWeaponWheelCount, OthersShowAboveOneAndFoundAtZero);
}

static void JonesWeaponWheelCountTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheelCount);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelCountTest_RunAllTests);
}
