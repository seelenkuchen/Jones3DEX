// Added: tests of the right-stick camera invert keys at control startup. They use a real
// temporary directory through the Babylon file system, like the control-scheme tests.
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

TEST_GROUP(JonesControlInvert);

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
}

TEST_SETUP(JonesControlInvert)
{
    std::error_code error;
    g_tempDir = std::filesystem::temp_directory_path(error);
    if ( error )
    {
        FAIL("no temporary directory");
    }

    g_tempDir /= "jones3d-control-invert-" + std::to_string(std::rand());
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

TEST_TEAR_DOWN(JonesControlInvert)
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

TEST(JonesControlInvert, MissingKeysStayOffAndAreNotWritten)
{
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX));
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY));
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY));

    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());

    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX));
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY));
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY));
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
}

TEST(JonesControlInvert, StoredKeysAreReadAtStartup)
{
    TEST_ASSERT_TRUE(stdConfig_SetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX, true));
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());

#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_TRUE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
    TEST_ASSERT_TRUE(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX, false));
#else
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
#endif

    ResetModule();
    TEST_ASSERT_TRUE(stdConfig_SetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY, true));
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());

#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_TRUE(sithModernCamera_GetInvertX());
    TEST_ASSERT_TRUE(sithModernCamera_GetInvertY());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
#else
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
#endif
    TEST_ASSERT_TRUE(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX, false));
    TEST_ASSERT_TRUE(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY, false));
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX));
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY));

    sithModernCamera_ResetGlobals();
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
}

TEST(JonesControlInvert, StoredMouseKeysAreReadAtStartup)
{
    TEST_ASSERT_TRUE(stdConfig_SetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX, true));
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());

#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_TRUE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
#else
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
#endif

    ResetModule();
    TEST_ASSERT_TRUE(stdConfig_SetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY, true));
    TEST_ASSERT_EQUAL_INT(0, JonesControl_Startup());

#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_TRUE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_TRUE(sithModernCamera_GetInvertMouseY());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
#else
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
#endif
    TEST_ASSERT_TRUE(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX, false));
    TEST_ASSERT_TRUE(stdConfig_GetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY, false));
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX));
    TEST_ASSERT_FALSE(stdConfig_Contains(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY));
}

static void JonesControlInvert_RunAllTests(void)
{
    RUN_TEST_CASE(JonesControlInvert, MissingKeysStayOffAndAreNotWritten);
    RUN_TEST_CASE(JonesControlInvert, StoredKeysAreReadAtStartup);
    RUN_TEST_CASE(JonesControlInvert, StoredMouseKeysAreReadAtStartup);
}

extern "C" void TEST_JonesControlInvert_GROUP_RUNNER(void)
{
    JonesControlInvert_RunAllTests();
}
