add_executable(rdModel3Tests
    rdModel3Test.c
    rdModel3TestHost.h
    ../rdModel3.c
    ../rdModel3Flame.c
    ../rdSprite.c
    ../../Math/rdMatrix.c
    ../../Math/rdVector.c
)

if(MSVC)
    target_compile_options(rdModel3Tests PRIVATE "/FI${CMAKE_CURRENT_SOURCE_DIR}/rdModel3TestHost.h")
else()
    target_compile_options(rdModel3Tests PRIVATE -include "${CMAKE_CURRENT_SOURCE_DIR}/rdModel3TestHost.h")
endif()

# The complete model translation unit also retains material/configuration symbols.
# This test executable never opens a window or graphics device.
target_link_libraries(rdModel3Tests PRIVATE rdroid unity j3dTestSupport w32util)
set_target_properties(rdModel3Tests PROPERTIES FOLDER "Tests/Libs/rdroid")

add_test(NAME rdroid.Model3 COMMAND rdModel3Tests)
set_tests_properties(rdroid.Model3 PROPERTIES LABELS "unit;rdroid;primitives" TIMEOUT 60)

add_executable(rdParticleEffectTests
    rdParticleEffectTest.c
    ../rdParticleEffect.c
)
target_link_libraries(rdParticleEffectTests PRIVATE rdroid unity)
set_target_properties(rdParticleEffectTests PROPERTIES FOLDER "Tests/Libs/rdroid")

add_test(NAME rdroid.ParticleEffect COMMAND rdParticleEffectTests)
set_tests_properties(rdroid.ParticleEffect PROPERTIES LABELS "unit;rdroid;primitives" TIMEOUT 60)

add_executable(rdParticleNearFieldTests
    rdParticleNearFieldTest.c
    ../rdParticleNearField.c
)
target_link_libraries(rdParticleNearFieldTests PRIVATE rdroid unity)
set_target_properties(rdParticleNearFieldTests PROPERTIES FOLDER "Tests/Libs/rdroid")

add_test(NAME rdroid.ParticleNearField COMMAND rdParticleNearFieldTests)
set_tests_properties(rdroid.ParticleNearField PROPERTIES LABELS "unit;rdroid;primitives" TIMEOUT 60)

add_executable(rdParticleTests
    rdParticleTest.c
    rdParticleTestHost.h
    ../rdParticle.c
    ../rdParticleEffect.c
    ../rdParticleEffectDraw.c
    ../../Math/rdMatrix.c
    ../../Math/rdVector.c
)

if(MSVC)
    target_compile_options(rdParticleTests PRIVATE "/FI${CMAKE_CURRENT_SOURCE_DIR}/rdParticleTestHost.h")
else()
    target_compile_options(rdParticleTests PRIVATE -include "${CMAKE_CURRENT_SOURCE_DIR}/rdParticleTestHost.h")
endif()

target_link_libraries(rdParticleTests PRIVATE rdroid unity j3dTestSupport w32util)
set_target_properties(rdParticleTests PROPERTIES FOLDER "Tests/Libs/rdroid")

add_test(NAME rdroid.Particle COMMAND rdParticleTests)
set_tests_properties(rdroid.Particle PROPERTIES LABELS "unit;rdroid;primitives" TIMEOUT 60)
