// Added: the game loop's side of a lost graphics card: no further frame, no save and no load. The
// message and the end of the process are in Platform/Babylon/Tests/JonesDeviceLostTest.cpp.
#include <unity_fixture.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <system_error>

#include <babylon/cvars/Registry.h>
#include <babylon/files/FileSystem.h>
#include <babylon/files/SdlFileSystem.h>
#include <babylon/platform/NullPlatform.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/NullDevice.h>
#include <babylon/time/NullClock.h>

#include <Jones3D/Main/JonesMain.h>

#include <sith/Dss/sithGamesave.h>
#include <sith/World/sithWorld.h>

#include <std/Babylon/stdBabylon.h>
#include <std/General/std.h>
#include <std/General/stdDisplay.h>
#include <std/General/stdPlatform.h>

TEST_GROUP(JonesDeviceLostGame);

namespace
{
    constexpr const char* kSaveName = "jones-device-lost.nds";

    babylon::time::NullClock g_clock;
    babylon::time::NullClock g_virtualClock;
    babylon::platform::NullPlatform g_platform;
    babylon::cvars::Registry g_cvars;
    std::unique_ptr<babylon::files::FileSystem> g_pFileSystem;
    std::unique_ptr<babylon::render::NullDevice> g_pDevice;
    StdBabylonContext g_context;
    tHostServices g_hostServices;
    tHostServices* g_pPrevStdServices  = nullptr;
    tHostServices* g_pPrevSithServices = nullptr;
    SithWorld* g_pPrevWorld            = nullptr;
    SithWorld g_world;
}

TEST_SETUP(JonesDeviceLostGame)
{
    g_pPrevStdServices  = std_g_pHS;
    g_pPrevSithServices = sith_g_pHS;
    g_pPrevWorld        = sithWorld_g_pCurrentWorld;
    g_hostServices      = {};
    stdPlatform_InitServices(&g_hostServices);
    std_g_pHS  = &g_hostServices;
    sith_g_pHS = &g_hostServices;

    g_pFileSystem             = babylon::files::createSdlFileSystem();
    g_pDevice                 = babylon::render::createNullDevice();
    g_context                 = {};
    g_context.pClock          = &g_clock;
    g_context.pVirtualClock   = &g_virtualClock;
    g_context.pFileSystem     = g_pFileSystem.get();
    g_context.pPlatform       = &g_platform;
    g_context.pScriptPlatform = &g_platform;
    g_context.pCvars          = &g_cvars;
    g_context.pRenderDevice   = g_pDevice.get();
    stdBabylon_SetContext(&g_context);
}

TEST_TEAR_DOWN(JonesDeviceLostGame)
{
    sithGamesave_ResetGlobals();
    stdBabylon_SetContext(nullptr);
    g_pDevice.reset();
    g_pFileSystem.reset();
    sithWorld_g_pCurrentWorld = g_pPrevWorld;
    std_g_pHS                 = g_pPrevStdServices;
    sith_g_pHS                = g_pPrevSithServices;
    std::error_code error;
    std::filesystem::remove(kSaveName, error);
}

TEST(JonesDeviceLostGame, TheLoopEndsWithoutAFrameSaveOrLoad)
{
    // A load is waiting for the end of the frame, as after a pick in the menu.
    TEST_ASSERT_TRUE(std::ofstream(kSaveName).good());
    sithWorld_g_pCurrentWorld = &g_world;
    TEST_ASSERT_EQUAL_INT(0, sithGamesave_Restore(kSaveName, 1));

    TEST_ASSERT_FALSE(stdDisplay_IsDeviceLost());
    g_pDevice->loseAt(babylon::render::DriverCall::Submit);
    babylon::render::CommandList list = g_pDevice->beginFrame();
    TEST_ASSERT_FALSE(g_pDevice->submit(list));
    TEST_ASSERT_TRUE(stdDisplay_IsDeviceLost());

    // The game was never started: a frame would crash here.
    TEST_ASSERT_EQUAL_INT(1, JonesMain_Process());
    TEST_ASSERT_EQUAL_INT(1, JonesMain_Process());

    TEST_ASSERT_EQUAL_INT(0, JonesMain_ProcessGamesaveState());
    const char* pFilename = nullptr;
    TEST_ASSERT_EQUAL_INT(SITHGAMESAVE_RESTORE, sithGamesave_GetState(&pFilename));
    TEST_ASSERT_EQUAL_STRING(kSaveName, pFilename);
}

static void JonesDeviceLostGame_RunAllTests(void)
{
    RUN_TEST_CASE(JonesDeviceLostGame, TheLoopEndsWithoutAFrameSaveOrLoad);
}

extern "C" void TEST_JonesDeviceLostGame_GROUP_RUNNER(void)
{
    JonesDeviceLostGame_RunAllTests();
}
