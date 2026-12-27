// Added: translator output with Default to Run on and off (ADR-0029, amendment 2026-12-27).
#include <unity_fixture.h>

#include <string.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithWorld.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/General/stdMath.h>
#include <std/General/stdUtil.h>

#include "sithModernKeyboardTestSupport.h"

TEST_GROUP(sithModernRunKey);

#define SITHMODERN_TEST_RUNBIT_OFF 0x04
#define SITHMODERN_TEST_RUNBIT_ON  0x06
#define SITHMODERN_TEST_STICK_WALK 0.35f
#define SITHMODERN_TEST_STICK_RUN  1.0f

TEST_SETUP(sithModernRunKey)
{
    sithModernKeyboardTest_Startup();
    sithModernKeyboardTest_ResetStick();
    sithModernCamera_ResetGlobals();
}

TEST_TEAR_DOWN(sithModernRunKey)
{
    sithModernKeyboardTest_ResetStick();
    sithModernKeyboardTest_Shutdown();
}

TEST(sithModernRunKey, RunBitOnSmallStickPushWalksFullPushRuns)
{
#ifdef J3D_QOL_IMPROVEMENTS
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERN_TEST_RUNBIT_ON;

    // A small stick push is a walk: the bit alone cannot turn it into a run, so ACT1 reads held.
    sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_WALK);
    sithModernControls_Update(pPlayer, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

    // A full push runs: the bit is already on and ACT1 reads released.
    sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_RUN);
    sithModernControls_Update(pPlayer, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
#endif
}

TEST(sithModernRunKey, RunBitOnKeysRunAndShiftWalks)
{
#ifdef J3D_QOL_IMPROVEMENTS
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERN_TEST_RUNBIT_ON;

    // With the option on the movement keys run by default.
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

    // Holding Shift (ACT1) walks them instead, at the walking amount.
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_FLOAT(0.5f, sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
#endif
}

TEST(sithModernRunKey, RunBitOffLeavesTheRealAct1Alone)
{
#ifdef J3D_QOL_IMPROVEMENTS
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERN_TEST_RUNBIT_OFF;

    // With the option off a small stick push walks and the real ACT1 binding shows through.
    sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_WALK);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

    // A full push runs through RUNFWD as before.
    sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_RUN);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    sithModernKeyboardTest_ResetStick();

    // The keys walk until Shift is held, and Shift stays a real key.
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernControls_Update(pPlayer, 0.01f);
#endif
}

TEST(sithModernRunKey, RunBitOnRelativeStatesObeyTheTranslator)
{
#ifdef J3D_QOL_IMPROVEMENTS
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERN_TEST_RUNBIT_ON;
    pPlayer->moveStatus = SITHPLAYERMOVE_PUSHING;

    sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_WALK);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

    sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_RUN);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
#endif
}

TEST(sithModernRunKey, RunBitOnVehicleKeepsTheRealAct1AndBoost)
{
#ifdef J3D_QOL_IMPROVEMENTS
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_SetModernGamepadStyle(true);
    sithPlayerControls_SetVehicleBoardedThing(pPlayer);

    const int aOptions[] = { SITHMODERN_TEST_RUNBIT_OFF, SITHMODERN_TEST_RUNBIT_ON };
    for ( size_t i = 0; i < STD_ARRAYLEN(aOptions); ++i )
    {
        sithControl_g_controlOptions = aOptions[i];
        sithModernControls_Update(pPlayer, 0.01f);
        sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_WALK);
        sithModernControls_Update(pPlayer, 0.01f);

        // A vehicle's boost reads the real ACT1; the walk override must not hold it.
        TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

        sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
        sithModernControls_Update(pPlayer, 0.01f);
        TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
        sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
        sithModernKeyboardTest_ResetStick();

        // The Modern vehicle's LT (target lock) is still the boost.
        sithModernKeyboardTest_ReadKey(STDKEY_F, 1);
        sithModernControls_Update(pPlayer, 0.01f);
        TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
        sithModernKeyboardTest_ReadKey(STDKEY_F, 0);
        sithModernControls_Update(pPlayer, 0.01f);
        TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    }

    sithPlayerControls_SetVehicleBoardedThing(NULL);
#endif
}

TEST(sithModernRunKey, RunBitOnSwimmingKeepsTheRealAct1)
{
#ifdef J3D_QOL_IMPROVEMENTS
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    pPlayer->moveStatus = SITHPLAYERMOVE_SWIMIDLE;

    const int aOptions[] = { SITHMODERN_TEST_RUNBIT_OFF, SITHMODERN_TEST_RUNBIT_ON };
    for ( size_t i = 0; i < STD_ARRAYLEN(aOptions); ++i )
    {
        sithControl_g_controlOptions = aOptions[i];

        // On the surface the stick still moves camera-relative; its boost reads the real key.
        pPlayer->moveInfo.physics.flags |= SITH_PF_ONWATERSURFACE;
        sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_WALK);
        sithModernControls_Update(pPlayer, 0.01f);
        TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

        sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
        sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_WALK);
        sithModernControls_Update(pPlayer, 0.01f);
        TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
        sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);

        // Underwater the swim thrust uses the real keys too.
        pPlayer->moveInfo.physics.flags &= ~SITH_PF_ONWATERSURFACE;
        sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_WALK);
        sithModernControls_Update(pPlayer, 0.01f);
        TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
        TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

        sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
        sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_WALK);
        sithModernControls_Update(pPlayer, 0.01f);
        TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
        sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    }

    sithModernKeyboardTest_ResetStick();
#endif
}

TEST(sithModernRunKey, RunBitOnStatesWithoutTranslatorKeepTheRealAct1)
{
#ifdef J3D_QOL_IMPROVEMENTS
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    pPlayer->moveStatus = SITHPLAYERMOVE_FALLING;
    pPlayer->attach.flags = 0;

    const int aOptions[] = { SITHMODERN_TEST_RUNBIT_OFF, SITHMODERN_TEST_RUNBIT_ON };
    for ( size_t i = 0; i < STD_ARRAYLEN(aOptions); ++i )
    {
        sithControl_g_controlOptions = aOptions[i];
        sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_WALK);
        sithModernControls_Update(pPlayer, 0.01f);
        TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

        sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
        sithModernControls_Update(pPlayer, 0.01f);
        TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
        sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    }

    sithModernKeyboardTest_ResetStick();
#endif
}

TEST(sithModernRunKey, TranslatorIsOffInNonQolBuilds)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERN_TEST_RUNBIT_ON;

    sithModernKeyboardTest_SetStick(0.0f, -SITHMODERN_TEST_STICK_WALK);
    sithModernControls_Update(pPlayer, 0.01f);

    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(1, 0), sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    sithModernKeyboardTest_ResetStick();
}

TEST_GROUP_RUNNER(sithModernRunKey)
{
    RUN_TEST_CASE(sithModernRunKey, RunBitOnSmallStickPushWalksFullPushRuns);
    RUN_TEST_CASE(sithModernRunKey, RunBitOnKeysRunAndShiftWalks);
    RUN_TEST_CASE(sithModernRunKey, RunBitOffLeavesTheRealAct1Alone);
    RUN_TEST_CASE(sithModernRunKey, RunBitOnRelativeStatesObeyTheTranslator);
    RUN_TEST_CASE(sithModernRunKey, RunBitOnVehicleKeepsTheRealAct1AndBoost);
    RUN_TEST_CASE(sithModernRunKey, RunBitOnSwimmingKeepsTheRealAct1);
    RUN_TEST_CASE(sithModernRunKey, RunBitOnStatesWithoutTranslatorKeepTheRealAct1);
    RUN_TEST_CASE(sithModernRunKey, TranslatorIsOffInNonQolBuilds);
}
