#include <unity_fixture.h>

#include <stdio.h>

void TEST_sithModel_GROUP_RUNNER(void);
void TEST_sithTemplate_GROUP_RUNNER(void);
void TEST_sithThingBinary_GROUP_RUNNER(void);
void TEST_sithThingParseArg_GROUP_RUNNER(void);
void TEST_sithVoice_GROUP_RUNNER(void);
void TEST_sithWeaponKeys_GROUP_RUNNER(void);
void TEST_sithCog_GROUP_RUNNER(void);
void TEST_sithCogParse_GROUP_RUNNER(void);
void TEST_sithGamesave_GROUP_RUNNER(void);
void TEST_sithGamesaveExtra_GROUP_RUNNER(void);
void TEST_sithWeaponSlots_GROUP_RUNNER(void);
void TEST_sithHealthChoice_GROUP_RUNNER(void);
void TEST_sithControl_GROUP_RUNNER(void);
void TEST_sithModernControls_GROUP_RUNNER(void);
void TEST_sithModernCompute_GROUP_RUNNER(void);
void TEST_sithModernMode_GROUP_RUNNER(void);
void TEST_sithModernLock_GROUP_RUNNER(void);
void TEST_sithModernClimbDown_GROUP_RUNNER(void);
void TEST_sithModernTimedStep_GROUP_RUNNER(void);
void TEST_sithModernSlowWalk_GROUP_RUNNER(void);
void TEST_sithModernRunKey_GROUP_RUNNER(void);
void TEST_sithModernSlowWalkUpdate_GROUP_RUNNER(void);
void TEST_sithModernLockedWalk_GROUP_RUNNER(void);
void TEST_sithModernStepHold_GROUP_RUNNER(void);
void TEST_sithModernQuickStepRepeat_GROUP_RUNNER(void);
void TEST_sithModernSlowWalkTap_GROUP_RUNNER(void);
void TEST_sithCamera_GROUP_RUNNER(void);
void TEST_sithModernCamera_GROUP_RUNNER(void);
void TEST_sithPhysics_GROUP_RUNNER(void);
void TEST_sithRender_GROUP_RUNNER(void);
void TEST_sithRenderShadowEmitters_GROUP_RUNNER(void);
void TEST_sithRenderFadePlate_GROUP_RUNNER(void);
void TEST_sithFirelight_GROUP_RUNNER(void);
void TEST_sithParticleStyle_GROUP_RUNNER(void);
void TEST_sithParticle_GROUP_RUNNER(void);
void TEST_sithExplosionRing_GROUP_RUNNER(void);
void TEST_sithFirelightFlame_GROUP_RUNNER(void);
void TEST_sithMineCarLamps_GROUP_RUNNER(void);
void TEST_sithParticleClouds_GROUP_RUNNER(void);
void TEST_sithStarField_GROUP_RUNNER(void);
void TEST_sithSkyPicture_GROUP_RUNNER(void);
void TEST_sithSkyCloudMask_GROUP_RUNNER(void);
void TEST_sithStarrySky_GROUP_RUNNER(void);

static void SithTest_RunAllTests(void)
{
    TEST_sithThingBinary_GROUP_RUNNER();
    TEST_sithThingParseArg_GROUP_RUNNER();
    TEST_sithModel_GROUP_RUNNER();
    TEST_sithTemplate_GROUP_RUNNER();
    TEST_sithVoice_GROUP_RUNNER();
    TEST_sithWeaponKeys_GROUP_RUNNER();
    TEST_sithCog_GROUP_RUNNER();
    TEST_sithCogParse_GROUP_RUNNER();
    TEST_sithGamesave_GROUP_RUNNER();
    TEST_sithGamesaveExtra_GROUP_RUNNER();
    TEST_sithWeaponSlots_GROUP_RUNNER();
    TEST_sithHealthChoice_GROUP_RUNNER();
    TEST_sithControl_GROUP_RUNNER();
    TEST_sithModernControls_GROUP_RUNNER();
    TEST_sithModernCompute_GROUP_RUNNER();
    TEST_sithModernMode_GROUP_RUNNER();
    TEST_sithModernLock_GROUP_RUNNER();
    TEST_sithModernClimbDown_GROUP_RUNNER();
    TEST_sithModernTimedStep_GROUP_RUNNER();
    TEST_sithModernSlowWalk_GROUP_RUNNER();
    TEST_sithModernRunKey_GROUP_RUNNER();
    TEST_sithModernSlowWalkUpdate_GROUP_RUNNER();
    TEST_sithModernLockedWalk_GROUP_RUNNER();
    TEST_sithModernStepHold_GROUP_RUNNER();
    TEST_sithModernQuickStepRepeat_GROUP_RUNNER();
    TEST_sithModernSlowWalkTap_GROUP_RUNNER();
    TEST_sithCamera_GROUP_RUNNER();
    TEST_sithModernCamera_GROUP_RUNNER();
    TEST_sithPhysics_GROUP_RUNNER();
    TEST_sithRender_GROUP_RUNNER();
    TEST_sithRenderShadowEmitters_GROUP_RUNNER();
    TEST_sithRenderFadePlate_GROUP_RUNNER();
    TEST_sithFirelight_GROUP_RUNNER();
    TEST_sithParticleStyle_GROUP_RUNNER();
    TEST_sithParticle_GROUP_RUNNER();
    TEST_sithExplosionRing_GROUP_RUNNER();
    TEST_sithFirelightFlame_GROUP_RUNNER();
    TEST_sithMineCarLamps_GROUP_RUNNER();
    TEST_sithParticleClouds_GROUP_RUNNER();
    TEST_sithStarField_GROUP_RUNNER();
    TEST_sithSkyPicture_GROUP_RUNNER();
    TEST_sithSkyCloudMask_GROUP_RUNNER();
    TEST_sithStarrySky_GROUP_RUNNER();
}

// Added: the entry name is overridable so the Babylon column's test main can call this runner
// after it has installed the platform context (J3D_TEST_RUNNER_ENTRY=j3dTestRunner_Main); plain
// builds keep main.
#ifndef J3D_TEST_RUNNER_ENTRY
#define J3D_TEST_RUNNER_ENTRY main
#endif

int J3D_TEST_RUNNER_ENTRY(int argc, const char* argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    return UnityMain(argc, argv, SithTest_RunAllTests);
}
