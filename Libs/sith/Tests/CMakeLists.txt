set(SITH_TEST_SOURCES
    sithTestRunner.c
    sithGamesaveTest.c
    sithGamesaveExtraTest.c
    sithWeaponSlotsTest.c
    sithHealthChoiceTest.c
    sithControlTest.c
    sithModernControlsTest.c
    sithModernControlsTestSupport.c
    sithModernComputeTest.c
    sithModernModeTest.c
    sithModernLockTest.c
    sithModernClimbDownTest.c
    sithModernTimedStepTest.c
    sithModernSlowWalkTest.c
    sithModernRunKeyTest.c
    sithModernSlowWalkUpdateTest.c
    sithModernLockedWalkTest.c
    sithModernStepHoldTest.c
    sithModernStepTestSupport.c
    sithModernQuickStepRepeatTest.c
    sithModernSlowWalkTapTest.c
    sithModernKeyboardTestSupport.c
    ../Cog/Tests/sithCogTest.c
    ../Cog/Tests/sithCogParseTest.c
    ../Engine/Tests/sithCameraTest.c
    ../Engine/Tests/sithModernCameraTest.c
    ../Engine/Tests/sithPhysicsTest.c
    ../Engine/Tests/sithRenderTest.c
    ../Engine/Tests/sithRenderShadowEmittersTest.c
    ../Engine/Tests/sithRenderFadePlateTest.c
    ../Engine/Tests/sithFirelightTest.c
    ../Engine/Tests/sithParticleStyleTest.c
    ../Engine/Tests/sithParticleTest.c
    ../Engine/Tests/sithExplosionRingTest.c
    ../Engine/Tests/sithFirelightFlameTest.c
    ../Engine/Tests/sithMineCarLampsTest.c
    ../Engine/Tests/sithParticleCloudsTest.c
    ../Engine/Tests/sithStarFieldTest.c
    ../Engine/Tests/sithSkyPictureTest.c
    ../Engine/Tests/sithSkyCloudMaskTest.c
    ../Engine/Tests/sithStarrySkyTest.c
    ../World/Tests/sithModelTest.c
    ../World/Tests/sithTemplateTest.c
    ../World/Tests/sithThingTest.c
    ../World/Tests/sithVoiceTest.c
    ../World/Tests/sithWeaponKeysTest.c
)

set(SITH_TESTED_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/../Cog/sithCog.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithPhysics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithRender.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithRenderShadowEmitters.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithRenderFadePlate.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithExplosionRing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithParticleClouds.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../rdroid/Primitives/rdParticleEffectDraw.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithFirelightFlame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithStarrySky.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../World/sithTemplate.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../World/sithThing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../World/sithVoice.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../std/General/stdConffile.c"
)

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Cog/sithCog.c" PROPERTY COMPILE_DEFINITIONS
    sithConsole_PrintString=sithCogTest_PrintString
)

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithExplosionRing.c" PROPERTY COMPILE_DEFINITIONS
    sithTemplate_CacheFind=sithExplosionRingTest_CacheFind
    sithTemplate_GetTemplate=sithExplosionRingTest_ForbiddenGetTemplate
    rdParticleEffect_Draw=sithExplosionRingTest_Draw
)

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithParticleClouds.c" PROPERTY COMPILE_DEFINITIONS
    sithRender_IsThingSectorVisible=sithParticleCloudsTest_IsThingSectorVisible
    sithThing_Draw=sithParticleCloudsTest_DrawThing
)

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../../rdroid/Primitives/rdParticleEffectDraw.c" PROPERTY COMPILE_DEFINITIONS
    rdCache_GetAlphaProcEntry=sithExplosionRingTest_GetAlphaProcEntry
    rdCache_AddAlphaProcFace=sithExplosionRingTest_AddAlphaProcFace
    rdClip_VerticesToPlane=sithExplosionRingTest_VerticesToPlane
    rdQClip_VerticesInFrustrum=sithExplosionRingTest_VerticesInFrustrum
)

# Added: M11.3. The sithRender test records the static shadow caster upload by renaming the std3D call in
# its test copy of sithRender.c. The prototype is force-included, as the physics seams already are.
set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithRender.c" APPEND PROPERTY COMPILE_DEFINITIONS
    std3D_SetStaticShadowCasters=sithRenderTest_SetStaticShadowCasters
    std3D_SetStaticPointShadowCasters=sithRenderTest_SetStaticPointShadowCasters
)
if (MSVC)
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithRender.c" APPEND PROPERTY COMPILE_OPTIONS
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Tests/sithRenderTestSeams.h"
    )
else()
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithRender.c" APPEND PROPERTY COMPILE_OPTIONS
        "-include" "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Tests/sithRenderTestSeams.h"
    )
endif()

# Added: M11.4b. The shadow-emitter collection records its std3D_SetShadowEmitters call the same way,
# so its End step is observed through the seam instead of the renderer.
set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithRenderShadowEmitters.c" APPEND PROPERTY COMPILE_DEFINITIONS
    std3D_SetShadowEmitters=sithRenderTest_SetShadowEmitters
)
if (MSVC)
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithRenderShadowEmitters.c" APPEND PROPERTY COMPILE_OPTIONS
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Tests/sithRenderTestSeams.h"
    )
else()
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithRenderShadowEmitters.c" APPEND PROPERTY COMPILE_OPTIONS
        "-include" "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Tests/sithRenderTestSeams.h"
    )
endif()

# Added: the flame pose and glow pulse test records the final pose and sprite scale through a seam
# that renames the draw-only setters in its test copy of sithFirelightFlame.c.
if (MSVC)
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithFirelightFlame.c" APPEND PROPERTY COMPILE_OPTIONS
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Tests/sithFirelightFlameTestSeams.h"
    )
else()
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithFirelightFlame.c" APPEND PROPERTY COMPILE_OPTIONS
        "-include" "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Tests/sithFirelightFlameTestSeams.h"
    )
endif()

# Added: the starry sky's test copy hands its faces and its star texture to a recorder (ADR-0049).
if (MSVC)
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithStarrySky.c" APPEND PROPERTY COMPILE_OPTIONS
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Tests/sithStarrySkyTestSeams.h"
    )
else()
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithStarrySky.c" APPEND PROPERTY COMPILE_OPTIONS
        "-include" "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Tests/sithStarrySkyTestSeams.h"
    )
endif()

# Observe the fixed integration step and the obsolete rate setting only in the
# test build of sithPhysics.c; the sith library is built without these seams.
if (MSVC)
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithPhysics.c" APPEND PROPERTY COMPILE_OPTIONS
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Tests/sithPhysicsTestSeams.h"
    )
else()
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/sithPhysics.c" APPEND PROPERTY COMPILE_OPTIONS
        "-include" "${CMAKE_CURRENT_SOURCE_DIR}/../Engine/Tests/sithPhysicsTestSeams.h"
    )
endif()

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../World/sithTemplate.c" PROPERTY COMPILE_DEFINITIONS
    rdThing_FreeEntry=sithThingTest_FreeRdThingEntry
    stdMemory_Malloc=sithThingTest_MemoryMalloc
    stdMemory_Free=sithThingTest_MemoryFree
    stdHashtbl_New=sithThingTest_HashtblNew
    stdHashtbl_Free=sithThingTest_HashtblFree
    stdHashtbl_Add=sithThingTest_HashtblAdd
    stdHashtbl_Find=sithThingTest_HashtblFind
    stdHashtbl_Remove=sithThingTest_HashtblRemove
)

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../World/sithThing.c" PROPERTY COMPILE_DEFINITIONS
    sithTemplate_GetTemplate=sithThingTest_GetTemplate
    sithModel_Load=sithThingTest_LoadModel
    sithSprite_Load=sithThingTest_LoadSprite
    sithParticle_Load=sithThingTest_LoadParticle
    sithPuppet_LoadPuppetClass=sithThingTest_LoadPuppetClass
    sithSoundClass_Load=sithThingTest_LoadSoundClass
    sithCog_Load=sithThingTest_LoadCog
    sithMaterial_Load=sithThingTest_LoadMaterial
    sithAIClass_Load=sithThingTest_LoadAIClass
    rdThing_FreeEntry=sithThingTest_FreeRdThingEntry
    rdThing_SetModel3=sithThingTest_SetModel3
    rdThing_SetSprite3=sithThingTest_SetSprite3
    rdThing_SetParticleCloud=sithThingTest_SetParticleCloud
    rdPuppet_New=sithThingTest_NewRdPuppet
    stdMemory_Malloc=sithThingTest_MemoryMalloc
    stdMemory_Free=sithThingTest_MemoryFree
    sithAI_AllocAIFrames=sithThingTest_AllocAIFrames
    stdHashtbl_New=sithThingTest_HashtblNew
    stdHashtbl_Free=sithThingTest_HashtblFree
    stdHashtbl_Add=sithThingTest_HashtblAdd
    stdHashtbl_Find=sithThingTest_HashtblFind
    stdConfig_GetInt=sithThingTest_ConfigGetInt
    stdConfig_Contains=sithThingTest_ConfigContains
    stdConfig_SetInt=sithThingTest_ConfigSetInt
    sithGetPerformanceLevel=sithThingTest_GetPerformanceLevel
    sithIntersect_IsSphereInSector=sithThingTest_IsSphereInSector
    sithSoundMixer_StopAllSoundsThing=sithThingTest_StopAllSoundsThing
    stdComm_IsGameActive=sithThingTest_IsGameActive
    stdComm_IsGameHost=sithThingTest_IsGameHost
)

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../../std/General/stdConffile.c" PROPERTY COMPILE_DEFINITIONS
    stdMemory_Malloc=sithThingTest_MemoryMalloc
    stdMemory_Free=sithThingTest_MemoryFree
)

add_executable(sithTests
    ${SITH_TEST_SOURCES}
    ${SITH_TESTED_SOURCES}
)

target_link_libraries(sithTests PRIVATE
    sith
    sound
    unity
    w32util
)

# Added: the Babylon column runs this suite under the adapter context.
std_use_babylon_test_main(sithTests "${CMAKE_CURRENT_SOURCE_DIR}/sithTestRunner.c")

target_compile_definitions(sithTests PRIVATE
    J3D_TEST
    SITH_TEST_TV_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../World/Tests/tv"
)

set_target_properties(sithTests PROPERTIES
    FOLDER "Tests/Libs/sith"
)

source_group("Tests" FILES ${SITH_TEST_SOURCES})
source_group("Tested Sources" FILES ${SITH_TESTED_SOURCES})

add_test(NAME sith COMMAND sithTests)
# The local fixtures perform bounded in-memory I/O; allow slower hosts and file reads.
set_tests_properties(sith PROPERTIES
    LABELS "unit;sith"
    TIMEOUT 60
)


# Added: the Default to Run bit and the climbing rate. The suite compiles the real player controls
# with the climbing test seam and drives the translator with the shared keyboard fixture.
add_library(sithModernClimbRunControls OBJECT ../Gameplay/sithPlayerControls.c)
target_compile_definitions(sithModernClimbRunControls PRIVATE J3D_TEST)
target_link_libraries(sithModernClimbRunControls PRIVATE sith)

add_executable(sithModernClimbRunTests
    sithModernClimbRunTestRunner.c
    sithModernClimbRunTest.c
    sithModernKeyboardTestSupport.c
    $<TARGET_OBJECTS:sithModernClimbRunControls>
)

target_compile_definitions(sithModernClimbRunTests PRIVATE J3D_TEST)
target_link_libraries(sithModernClimbRunTests PRIVATE
    sith
    sound
    unity
    w32util
)

std_use_babylon_test_main(sithModernClimbRunTests "${CMAKE_CURRENT_SOURCE_DIR}/sithModernClimbRunTestRunner.c")

set_target_properties(sithModernClimbRunTests PROPERTIES
    FOLDER "Tests/Libs/sith"
)

source_group("Tests" FILES
    sithModernClimbRunTestRunner.c
    sithModernClimbRunTest.c
    sithModernKeyboardTestSupport.c
    sithModernKeyboardTestSupport.h
)

add_test(NAME sith.ModernClimbRun COMMAND sithModernClimbRunTests)
set_tests_properties(sith.ModernClimbRun PROPERTIES
    LABELS "unit;sith"
    TIMEOUT 60
)

# Added: the game-side rumble triggers (ADR-0028). The Null column only: it links the three game
# functions from the sith library against the Null stdControl device side, so the adapter's test
# seam records exactly what each trigger forwarded. The Babylon column keeps its own platform and
# menu rumble coverage.
if (NOT J3D_PLATFORM_BABYLON)
    add_executable(sithRumbleTests
        ../World/Tests/sithRumbleTestRunner.c
        ../World/Tests/sithRumbleTest.c
        ../../std/Null/stdControlNull.c
        ../../std/Null/stdControlDevicesNull.c
    )
    target_compile_definitions(sithRumbleTests PRIVATE J3D_TEST)
    target_link_libraries(sithRumbleTests PRIVATE
        sith
        sound
        unity
        w32util
    )
    if (UNIX)
        target_link_libraries(sithRumbleTests PRIVATE m)
    endif()

    set_target_properties(sithRumbleTests PROPERTIES
        FOLDER "Tests/Libs/sith"
    )

    add_test(NAME sith.Rumble COMMAND sithRumbleTests)
    set_tests_properties(sith.Rumble PROPERTIES
        LABELS "unit;sith"
        TIMEOUT 60
    )
endif()

# Added: the interaction prompt's target query. The suite compiles the real player-action,
# player-control and collision modules with synthetic geometry and records the COG messages, so a
# test proves the prompt and the press agree and that a query leaves the collision scratch alone.
add_executable(sithInteractionTests
    sithInteractionTestRunner.c
    sithInteractionTest.c
    sithInteractionResetTest.c
    ../Engine/sithCollision.c
    ../Gameplay/sithPlayerActions.c
    ../Gameplay/sithPlayerControls.c
    ../Gameplay/sithWhip.c
)

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Gameplay/sithPlayerActions.c"
    PROPERTY COMPILE_DEFINITIONS
    sithCog_SurfaceSendMessage=sithInteractionTest_SurfaceSendMessage
    sithCog_ThingSendMessage=sithInteractionTest_ThingSendMessage
    sithCog_SendMessage=sithInteractionTest_SendMessage
    sithCog_SectorSendMessage=sithInteractionTest_SectorSendMessage
    sithCog_ThingSendMessageEx=sithInteractionTest_ThingSendMessageEx
)

target_compile_definitions(sithInteractionTests PRIVATE J3D_TEST)
target_link_libraries(sithInteractionTests PRIVATE
    sith
    sound
    unity
    w32util
)

# Added: the queued-key quick-whip case starts the real control read; the Babylon column needs
# the adapter context for that read.
std_use_babylon_test_main(sithInteractionTests "${CMAKE_CURRENT_SOURCE_DIR}/sithInteractionTestRunner.c")

set_target_properties(sithInteractionTests PROPERTIES
    FOLDER "Tests/Libs/sith"
)

source_group("Tests" FILES
    sithInteractionTestRunner.c
    sithInteractionTest.c
    sithInteractionResetTest.c
)

add_test(NAME sith.Interaction COMMAND sithInteractionTests)
set_tests_properties(sith.Interaction PROPERTIES
    LABELS "unit;sith"
    TIMEOUT 60
)

# Added: the easier-moves option's push/pull and air ledge-grab tests. The suite compiles the
# real player-action, player-control and collision modules with synthetic geometry.
add_executable(sithMoveAssistTests
    sithMoveAssistTestRunner.c
    sithMoveAssistTest.c
    sithMoveAssistTestSupport.c
    sithMoveAssistTestSupport.h
    sithClimbAlignTestSupport.c
    sithClimbAlignTestSupport.h
    sithMoveAssistPushTest.c
    sithMoveAssistLedgeTest.c
    sithClimbAlignTest.c
    ../Engine/sithCollision.c
    ../Gameplay/sithPlayerActions.c
    ../Gameplay/sithPlayerControls.c
)

target_compile_definitions(sithMoveAssistTests PRIVATE J3D_TEST)
target_link_libraries(sithMoveAssistTests PRIVATE
    sith
    sound
    unity
    w32util
)

std_use_babylon_test_main(sithMoveAssistTests "${CMAKE_CURRENT_SOURCE_DIR}/sithMoveAssistTestRunner.c")

set_target_properties(sithMoveAssistTests PROPERTIES
    FOLDER "Tests/Libs/sith"
)

source_group("Tests" FILES
    sithMoveAssistTestRunner.c
    sithMoveAssistTest.c
    sithMoveAssistTestSupport.c
    sithMoveAssistTestSupport.h
    sithClimbAlignTestSupport.c
    sithClimbAlignTestSupport.h
    sithMoveAssistPushTest.c
    sithMoveAssistLedgeTest.c
    sithClimbAlignTest.c
)

add_test(NAME sith.MoveAssist COMMAND sithMoveAssistTests)
set_tests_properties(sith.MoveAssist PROPERTIES
    LABELS "unit;sith"
    TIMEOUT 60
)

# Added: Auto-grab ladders and Keep pushing blocks. The suite drives the real player controls with real
# key and stick input in a small world, with the "I can't" voice renamed to a recorder.
add_library(sithAutoMoveControls OBJECT ../Gameplay/sithPlayerControls.c)
target_compile_definitions(sithAutoMoveControls PRIVATE
    J3D_TEST
    sithSoundClass_PlayVoiceModeRandom=sithAutoMoveTest_PlayVoiceModeRandom
)
target_link_libraries(sithAutoMoveControls PRIVATE sith)

add_executable(sithAutoMoveTests
    sithAutoMoveTestRunner.c
    sithAutoMoveTestSupport.c
    sithAutoMoveTestSupport.h
    sithLadderGrabTest.c
    sithLadderClimbUpTest.c
    sithModernKeyboardTestSupport.c
    sithPushChainTest.c
    sithPushCutShortTest.c
    $<TARGET_OBJECTS:sithAutoMoveControls>
)

target_compile_definitions(sithAutoMoveTests PRIVATE J3D_TEST)
target_link_libraries(sithAutoMoveTests PRIVATE
    sith
    sound
    unity
    w32util
)

std_use_babylon_test_main(sithAutoMoveTests "${CMAKE_CURRENT_SOURCE_DIR}/sithAutoMoveTestRunner.c")

set_target_properties(sithAutoMoveTests PROPERTIES
    FOLDER "Tests/Libs/sith"
)

source_group("Tests" FILES
    sithAutoMoveTestRunner.c
    sithAutoMoveTestSupport.c
    sithAutoMoveTestSupport.h
    sithLadderGrabTest.c
    sithLadderClimbUpTest.c
    sithModernKeyboardTestSupport.c
    sithPushChainTest.c
    sithPushCutShortTest.c
)

add_test(NAME sith.AutoMove COMMAND sithAutoMoveTests)
set_tests_properties(sith.AutoMove PROPERTIES
    LABELS "unit;sith"
    TIMEOUT 60
)

# Added: Faster moves. On the world, input and tick of the automatic moves above, with the script
# messages of the weapon update and of the animation markers renamed to recorders that act like the
# game's weapon scripts.
add_library(sithFasterMovesScripted OBJECT ../World/sithWeapon.c ../Engine/sithPuppet.c)
target_compile_definitions(sithFasterMovesScripted PRIVATE
    J3D_TEST
    sithCog_SendMessage=sithFastMountTest_SendMessage
    sithCog_ThingSendMessageEx=sithFastMountTest_ThingSendMessageEx
)
target_link_libraries(sithFasterMovesScripted PRIVATE sith)

add_executable(sithFasterMovesTests
    sithFasterMovesTestRunner.c
    sithFasterMovesTestSupport.c
    sithFasterMovesTestSupport.h
    sithAutoMoveTestSupport.c
    sithAutoMoveTestSupport.h
    sithModernKeyboardTestSupport.c
    sithFastMountTest.c
    sithCrouchTurnTest.c
    sithLedgeStepTest.c
    $<TARGET_OBJECTS:sithAutoMoveControls>
    $<TARGET_OBJECTS:sithFasterMovesScripted>
)

target_compile_definitions(sithFasterMovesTests PRIVATE J3D_TEST)
target_link_libraries(sithFasterMovesTests PRIVATE
    sith
    sound
    unity
    w32util
)

std_use_babylon_test_main(sithFasterMovesTests "${CMAKE_CURRENT_SOURCE_DIR}/sithFasterMovesTestRunner.c")

set_target_properties(sithFasterMovesTests PROPERTIES
    FOLDER "Tests/Libs/sith"
)

source_group("Tests" FILES
    sithFasterMovesTestRunner.c
    sithFasterMovesTestSupport.c
    sithFasterMovesTestSupport.h
    sithFastMountTest.c
    sithCrouchTurnTest.c
    sithLedgeStepTest.c
)

add_test(NAME sith.FasterMoves COMMAND sithFasterMovesTests)
set_tests_properties(sith.FasterMoves PROPERTIES
    LABELS "unit;sith"
    TIMEOUT 60
)

# Added: the HUD quick-select getters. The suite compiles the real player controls alone, with the
# COG send renamed to a recorder, so the health getter and the real health key path are compared.
add_library(sithQuickSelectControls OBJECT ../Gameplay/sithPlayerControls.c)
target_compile_definitions(sithQuickSelectControls PRIVATE
    J3D_TEST
    sithCog_SendMessage=sithQuickSelectTest_SendMessage
)
target_link_libraries(sithQuickSelectControls PRIVATE sith)

add_executable(sithQuickSelectTests
    sithQuickSelectTestRunner.c
    sithQuickSelectTest.c
    $<TARGET_OBJECTS:sithQuickSelectControls>
)

target_compile_definitions(sithQuickSelectTests PRIVATE J3D_TEST)
target_link_libraries(sithQuickSelectTests PRIVATE
    sith
    sound
    unity
    w32util
)

set_target_properties(sithQuickSelectTests PROPERTIES
    FOLDER "Tests/Libs/sith"
)

source_group("Tests" FILES
    sithQuickSelectTestRunner.c
    sithQuickSelectTest.c
)

add_test(NAME sith.QuickSelect COMMAND sithQuickSelectTests)
set_tests_properties(sith.QuickSelect PROPERTIES
    LABELS "unit;sith"
    TIMEOUT 60
)

# Added: the Modern camera's hold-look switch. sithModernCamera.c is compiled here with stubs
# for the control and camera dependencies, so stick, mouse, target lock and Look snap inputs
# are exact and need no platform device.
add_executable(sithModernCameraHoldTests
    sithModernCameraHoldTestRunner.c
    ../Engine/Tests/sithModernCameraHoldTest.c
    ../Engine/sithModernCamera.c
)

target_include_directories(sithModernCameraHoldTests PRIVATE
    "${CMAKE_SOURCE_DIR}/Libs"
    "${CMAKE_SOURCE_DIR}/Libs/std/Null"
)
target_compile_definitions(sithModernCameraHoldTests PRIVATE J3D_TEST)

if (APPLE OR MSVC)
    target_link_libraries(sithModernCameraHoldTests PRIVATE
        j3dcore
        unity
    )
else()
    target_link_libraries(sithModernCameraHoldTests PRIVATE
        -Wl,--start-group
        j3dcore
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(sithModernCameraHoldTests PROPERTIES
    FOLDER "Tests/Libs/sith"
)

source_group("Tests" FILES
    sithModernCameraHoldTestRunner.c
    ../Engine/Tests/sithModernCameraHoldTest.c
)

add_test(NAME sith.ModernCameraHold COMMAND sithModernCameraHoldTests)
set_tests_properties(sith.ModernCameraHold PROPERTIES
    LABELS "unit;sith"
    TIMEOUT 60
)

# Added: the raft wake's sprite (#49). The real sithFX.c and sithSprite.c load the shipped
# wake_ripple.spr and a stand-in default.spr from memory; everything around them is a seam. The
# effect exists only with the QOL improvements.
if (JONES3D_QOL_IMPROVEMENTS)
    add_executable(sithRaftWakeTests
        sithRaftWakeTestRunner.c
        sithRaftWakeTest.c
        ../Gameplay/sithFX.c
        ../World/sithSprite.c
    )

    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../Gameplay/sithFX.c" PROPERTY COMPILE_DEFINITIONS
        sithTemplate_GetTemplate=sithRaftWakeTest_GetTemplate
        sithThing_CreateThingAtPos=sithRaftWakeTest_CreateThingAtPos
        sithCollision_FindSectorInRadius=sithRaftWakeTest_FindSectorInRadius
        sithAnimate_StartAnimateSpriteSize=sithRaftWakeTest_StartAnimateSpriteSize
    )
    set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../World/sithSprite.c" PROPERTY COMPILE_DEFINITIONS
        stdConfig_GetInt=sithRaftWakeTest_ConfigGetInt
        stdConfig_Contains=sithRaftWakeTest_ConfigContains
        stdConfig_SetInt=sithRaftWakeTest_ConfigSetInt
    )

    target_compile_definitions(sithRaftWakeTests PRIVATE
        J3D_TEST
        SITHRAFTWAKE_TEST_RESOURCE_DIR="${CMAKE_SOURCE_DIR}/Data/resource"
    )
    target_link_libraries(sithRaftWakeTests PRIVATE
        sith
        sound
        unity
        w32util
    )

    set_target_properties(sithRaftWakeTests PROPERTIES
        FOLDER "Tests/Libs/sith"
    )

    source_group("Tests" FILES
        sithRaftWakeTestRunner.c
        sithRaftWakeTest.c
    )

    add_test(NAME sith.RaftWake COMMAND sithRaftWakeTests)
    set_tests_properties(sith.RaftWake PROPERTIES
        LABELS "unit;sith"
        TIMEOUT 60
    )
endif()
