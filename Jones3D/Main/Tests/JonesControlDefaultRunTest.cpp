// Added: Default to Run is applied at startup, so a stored value survives a restart.
#include <unity_fixture.h>

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>

#include <babylon/cvars/Registry.h>
#include <babylon/files/FileSystem.h>
#include <babylon/files/SdlFileSystem.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/NullPlatform.h>
#include <babylon/time/NullClock.h>

#include <j3dcore/j3d.h>

#include <Jones3D/Play/JonesControl.h>
#include <Jones3D/types.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Main/sithMain.h>

#include <std/Babylon/stdBabylon.h>
#include <std/General/std.h>
#include <std/General/stdConfig.h>
#include <std/General/stdControl.h>
#include <std/General/stdPlatform.h>

TEST_GROUP(JonesControlDefaultRun);

namespace
{
    tHostServices g_hostServices;
    babylon::platform::NullPlatform g_platform;
    babylon::time::NullClock g_clock;
    babylon::time::NullClock g_virtualClock;
    babylon::cvars::Registry g_cvars;
    StdBabylonContext g_context;
    std::unique_ptr<babylon::files::FileSystem> g_pFileSystem;

    std::filesystem::path g_tempDir;
    std::filesystem::path g_configPath;
    std::string g_keysetsDir;
    std::string g_installPath;

    int J3DAPI TestPrint(const char* pFormat, ...)
    {
        (void)pFormat;
        return 0;
    }

    bool J3DAPI ConfigFallbackHasStarted(void)
    {
        return true;
    }

    int J3DAPI ConfigFallbackGetInt(const char* pKey, int defaultValue)
    {
        (void)pKey;
        return defaultValue;
    }

    float J3DAPI ConfigFallbackGetFloat(const char* pKey, float defaultValue)
    {
        (void)pKey;
        return defaultValue;
    }

    int J3DAPI ConfigFallbackGetStr(const char* pKey, char* pDstStr, size_t size,
        const char* pDefaultValue)
    {
        (void)pKey;
        if ( pDstStr && size )
        {
            std::snprintf(pDstStr, size, "%s", pDefaultValue ? pDefaultValue : "");
        }
        return 0;
    }

    void SetupHostServices()
    {
        std::memset(&g_hostServices, 0, sizeof(g_hostServices));
        stdPlatform_InitServices(&g_hostServices);
        g_hostServices.pStatusPrint  = TestPrint;
        g_hostServices.pMessagePrint = TestPrint;
        g_hostServices.pWarningPrint = TestPrint;
        g_hostServices.pErrorPrint   = TestPrint;
        g_hostServices.pDebugPrint   = TestPrint;

        std_g_pHS  = &g_hostServices;
        sith_g_pHS = &g_hostServices;
    }

    void ResetModule()
    {
        if ( sithControl_IsOpen() )
        {
            static_cast<void>(sithControl_Close());
        }
        JonesControl_Shutdown();
        sithControl_Shutdown();
        sithControl_ResetGlobals();
        sithModernCamera_ResetGlobals();
    }

    bool RunBit(void)
    {
        return (sithControl_g_controlOptions & 0x02) != 0;
    }
}

TEST_SETUP(JonesControlDefaultRun)
{
    std::error_code error;
    g_tempDir = std::filesystem::temp_directory_path(error);
    if ( error )
    {
        FAIL("no temporary directory");
    }

    g_tempDir /= "jones3d-control-defaultrun-" + std::to_string(std::rand());
    std::filesystem::remove_all(g_tempDir, error);
    std::filesystem::create_directories(g_tempDir / "keysets", error);

    g_installPath = g_tempDir.string();
    g_keysetsDir  = (g_tempDir / "keysets").string();
    g_configPath  = g_tempDir / "Jones.cfg";

    g_pFileSystem = babylon::files::createSdlFileSystem();
    std::memset(&g_context, 0, sizeof(g_context));
    g_context.pClock          = &g_clock;
    g_context.pVirtualClock   = &g_virtualClock;
    g_context.pFileSystem     = g_pFileSystem.get();
    g_context.pPlatform       = &g_platform;
    g_context.pScriptPlatform = &g_platform;
    g_context.pWindow         = nullptr;
    g_context.pCvars          = &g_cvars;
    g_context.pRenderDevice   = nullptr;
    g_context.pAudioDevice    = nullptr;

    stdBabylon_SetContext(&g_context);
    SetupHostServices();

    const StdConfigFallback fallback = {
        ConfigFallbackHasStarted, ConfigFallbackGetInt, ConfigFallbackGetFloat, ConfigFallbackGetStr,
    };
    stdConfig_SetFallback(&fallback);

    stdStartup(&g_hostServices);
    TEST_ASSERT_TRUE(stdConfig_Startup(g_configPath.string().c_str()));
    TEST_ASSERT_TRUE(stdConfig_SetString(SITH_CFG_INSTALLPATH, g_installPath.c_str()));
    ResetModule();
}

TEST_TEAR_DOWN(JonesControlDefaultRun)
{
    ResetModule();

    if ( stdConfig_HasStarted() )
    {
        stdConfig_Shutdown();
    }
    stdShutdown();

    stdBabylon_SetContext(nullptr);
    std_g_pHS  = nullptr;
    sith_g_pHS = nullptr;
    g_pFileSystem.reset();

    std::error_code error;
    std::filesystem::remove_all(g_tempDir, error);
}

TEST(JonesControlDefaultRun, MissingKeysFollowTheBuildAndKeyboardStyle)
{
    TEST_ASSERT_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    TEST_ASSERT_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());

    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(1, 0), RunBit() ? 1 : 0);
    TEST_ASSERT_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    TEST_ASSERT_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

    // A Classic keyboard never gets the Modern default, even with both keys missing.
    TEST_ASSERT_TRUE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "classic"));
    ResetModule();
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_FALSE(RunBit());
    TEST_ASSERT_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    TEST_ASSERT_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));
}

TEST(JonesControlDefaultRun, StoredClassicFalseDoesNotSwitchModernOff)
{
    // The original key belongs to Classic; Modern has its own key and default.
    TEST_ASSERT_TRUE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    TEST_ASSERT_TRUE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "modern"));

    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(1, 0), RunBit() ? 1 : 0);
    TEST_ASSERT_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    TEST_ASSERT_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));

    // Classic still reads the same old false and stays off.
    TEST_ASSERT_TRUE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "classic"));
    ResetModule();
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_FALSE(RunBit());
    TEST_ASSERT_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    TEST_ASSERT_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
}

TEST(JonesControlDefaultRun, StoredClassicTrueSurvivesRestartInClassicStyle)
{
    TEST_ASSERT_TRUE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
    TEST_ASSERT_TRUE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "classic"));

    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_TRUE(RunBit());
    ResetModule();
    TEST_ASSERT_FALSE(RunBit());
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_TRUE(RunBit());
    TEST_ASSERT_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    TEST_ASSERT_TRUE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));

    // Modern never reads the Classic key: its own stored false keeps it off even with old true.
    TEST_ASSERT_TRUE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));
    TEST_ASSERT_TRUE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "modern"));
    ResetModule();
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
#if defined J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_FALSE(RunBit());
#else
    TEST_ASSERT_TRUE(RunBit()); // Added: QOL-off ignores the Modern style key
#endif
    TEST_ASSERT_TRUE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN));
    TEST_ASSERT_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, true));
    TEST_ASSERT_TRUE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(JonesControlDefaultRun, ModernSwitchIsRememberedAndClassicIsUnaffected)
{
    // Modern switched off, Classic on.
    TEST_ASSERT_TRUE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));
    TEST_ASSERT_TRUE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
    TEST_ASSERT_TRUE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "modern"));

    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_FALSE(RunBit());
    ResetModule();
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_FALSE(RunBit());
    TEST_ASSERT_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, true));
    TEST_ASSERT_TRUE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));

    // Classic still has its own true.
    TEST_ASSERT_TRUE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "classic"));
    ResetModule();
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_TRUE(RunBit());
    TEST_ASSERT_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, true));

    // The other way round: Modern on, Classic off.
    TEST_ASSERT_TRUE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, true));
    TEST_ASSERT_TRUE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    TEST_ASSERT_TRUE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "modern"));
    ResetModule();
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_TRUE(RunBit());
    TEST_ASSERT_TRUE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "classic"));
    ResetModule();
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_FALSE(RunBit());
    ResetModule();
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_FALSE(RunBit());
    TEST_ASSERT_TRUE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));
    TEST_ASSERT_FALSE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
}
#endif

#ifndef J3D_QOL_IMPROVEMENTS
TEST(JonesControlDefaultRun, QolOffUsesOnlyTheOriginalKey)
{
    // The Modern-style key is ignored in a QOL-off build.
    TEST_ASSERT_TRUE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, true));
    TEST_ASSERT_TRUE(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
        "modern"));
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_FALSE(RunBit());
    TEST_ASSERT_FALSE(stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN));

    // The original key still controls it.
    TEST_ASSERT_TRUE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, true));
    ResetModule();
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_TRUE(RunBit());
    TEST_ASSERT_TRUE(stdConfig_GetBool(SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN, false));

    TEST_ASSERT_TRUE(stdConfig_SetBool(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN, false));
    ResetModule();
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());
    TEST_ASSERT_FALSE(RunBit());
}
#endif

static void JonesControlDefaultRun_RunAllTests(void)
{
    RUN_TEST_CASE(JonesControlDefaultRun, MissingKeysFollowTheBuildAndKeyboardStyle);
    RUN_TEST_CASE(JonesControlDefaultRun, StoredClassicFalseDoesNotSwitchModernOff);
    RUN_TEST_CASE(JonesControlDefaultRun, StoredClassicTrueSurvivesRestartInClassicStyle);
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesControlDefaultRun, ModernSwitchIsRememberedAndClassicIsUnaffected);
#endif
#ifndef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesControlDefaultRun, QolOffUsesOnlyTheOriginalKey);
#endif
}

extern "C" void TEST_JonesControlDefaultRun_GROUP_RUNNER(void)
{
    JonesControlDefaultRun_RunAllTests();
}
