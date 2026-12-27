// Added: tests of the Modern keyboard quick whip key (ADR-0038). The real scheme binder is used
// through JonesControlSchemes_SetActiveScheme, with a temporary config and the scripted device
// keys, so the rule is measured and not copied.
#include <unity_fixture.h>

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iterator>
#include <memory>
#include <string>

#include <babylon/cvars/Registry.h>
#include <babylon/files/SdlFileSystem.h>
#include <babylon/platform/NullPlatform.h>
#include <babylon/time/NullClock.h>

#include <j3dcore/j3d.h>

#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Main/JonesMain.h>
#include <Jones3D/Play/JonesControl.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/types.h>

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Main/sithMain.h>

#include <std/Babylon/stdBabylon.h>
#include <std/General/std.h>
#include <std/General/stdConfig.h>
#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/General/stdPlatform.h>
#include <std/Null/stdControlNull.h>

TEST_GROUP(JonesQuickWhipKeyboard);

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
        jonesConfig_Shutdown();
        sithControl_Shutdown();
        sithControl_ResetGlobals();
        sithPlayer_g_pLocalPlayerThing = NULL;
        JonesHud_ResetGlobals();
        size_t aNoKeys[1] = { 0 };
        JonesMain_BindToggleMenuControlKeys(aNoKeys, 0);
    }

    void StartControls()
    {
        TEST_ASSERT_EQUAL_INT(0, sithControl_Startup(0));
        TEST_ASSERT_EQUAL_INT(1, sithControl_Open());
    }

    int ReadKeyState(SithControlFunction function)
    {
        int pressed = 0;
        return sithControl_GetKey(function, &pressed) != 0;
    }

    void PressKey(size_t keyId)
    {
        TEST_ASSERT_TRUE(stdControl_QueueKeyEvent((int)keyId, 1));
        stdControl_ReadControls();
    }

    void ReleaseKey(size_t keyId)
    {
        TEST_ASSERT_TRUE(stdControl_QueueKeyEvent((int)keyId, 0));
        stdControl_ReadControls();
    }

    void ExpectKeyPress(size_t keyId, SithControlFunction expectedFunction)
    {
        PressKey(keyId);
        TEST_ASSERT_EQUAL_INT(1, ReadKeyState(expectedFunction));
        ReleaseKey(keyId);
        TEST_ASSERT_EQUAL_INT(0, ReadKeyState(expectedFunction));
    }

    void ExpectKeyDoesNotPress(size_t keyId, SithControlFunction function)
    {
        PressKey(keyId);
        TEST_ASSERT_EQUAL_INT(0, ReadKeyState(function));
        ReleaseKey(keyId);
    }

    JonesControlsScheme MakeCustomSchemeWithoutE(const char* pName)
    {
        JonesControlsScheme scheme;
        TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_CreateScheme(pName, &scheme));

        for ( size_t action = 0; action < JONESCONTROL_ACTION_NUMACTIONS; ++action )
        {
            size_t index = 0;
            while ( index < JonesControlSchemes_GetNumBindings(&scheme,
                    (JonesControlActions)action) )
            {
                size_t controlId = 0;
                TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_GetBinding(&scheme,
                    (JonesControlActions)action, index, &controlId));
                if ( controlId == STDKEY_E )
                {
                    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_RemoveBinding(&scheme,
                        (JonesControlActions)action, index));
                }
                else
                {
                    ++index;
                }
            }
        }

        return scheme;
    }

    bool ToggleMenuBindsKey(size_t keyId)
    {
        size_t aKeys[JONESCONTROL_ACTION_MAXBINDS] = { 0 };
        size_t numKeys = JonesMain_GetToggleMenuControlKeys(aKeys, std::size(aKeys));
        for ( size_t i = 0; i < numKeys; ++i )
        {
            if ( aKeys[i] == keyId )
            {
                return true;
            }
        }
        return false;
    }
}

TEST_SETUP(JonesQuickWhipKeyboard)
{
    std::error_code error;
    g_tempDir = std::filesystem::temp_directory_path(error);
    if ( error )
    {
        FAIL("no temporary directory");
    }

    g_tempDir /= "jones3d-quickwhip-keyboard-" + std::to_string(std::rand());
    std::filesystem::remove_all(g_tempDir, error);
    std::filesystem::create_directories(g_tempDir / "keysets", error);

    g_installPath = g_tempDir.string();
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
    TEST_ASSERT_TRUE(stdConfig_SetBool(JONESCONTROL_CFG_CONTROLS_MOUSE, true));
    TEST_ASSERT_TRUE(stdConfig_SetBool(JONESCONTROL_CFG_CONTROLS_CONTROLLER, false));

    ResetModule();
}

TEST_TEAR_DOWN(JonesQuickWhipKeyboard)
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

TEST(JonesQuickWhipKeyboard, ModernSchemeBindsEToQuickWhip)
{
    StartControls();
    sithControl_SetModernKeyboardStyle(true);

    JonesControlsScheme scheme;
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetDefaultScheme(&scheme, 4));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&scheme));

    // The scheme itself does not gain an E row: the whip select key stays 1 and the step-left row
    // keeps its meaning.
    TEST_ASSERT_EQUAL_size_t(1,
        JonesControlSchemes_GetNumBindings(&scheme, JONESCONTROL_ACTION_WHIP));
    size_t whipKey = 0;
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_GetBinding(&scheme,
        JONESCONTROL_ACTION_WHIP, 0, &whipKey));
    TEST_ASSERT_EQUAL_size_t(STDKEY_1, whipKey);
    TEST_ASSERT_EQUAL_size_t(1,
        JonesControlSchemes_GetNumBindings(&scheme, JONESCONTROL_ACTION_STEPLEFT));

#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_TRUE(sithControl_IsKeyboardKeyBound(STDKEY_E));
    ExpectKeyPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT1);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT14);
#else
    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(STDKEY_E));
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT14);
#endif

    // Key 1 keeps selecting the whip in every build.
    ExpectKeyPress(STDKEY_1, SITHCONTROL_WSELECT1);
    ExpectKeyDoesNotPress(STDKEY_1, SITHCONTROL_QUICKWHIP);
}

TEST(JonesQuickWhipKeyboard, CustomSchemeWithoutEBindsEToQuickWhip)
{
    StartControls();
    sithControl_SetModernKeyboardStyle(true);

    JonesControlsScheme scheme = MakeCustomSchemeWithoutE("customNoE");
    TEST_ASSERT_EQUAL_size_t(0,
        JonesControlSchemes_GetNumBindings(&scheme, JONESCONTROL_ACTION_IMP3));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&scheme));

#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_TRUE(sithControl_IsKeyboardKeyBound(STDKEY_E));
    ExpectKeyPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT14);
#else
    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(STDKEY_E));
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT14);
#endif

    ExpectKeyPress(STDKEY_1, SITHCONTROL_WSELECT1);
    ExpectKeyDoesNotPress(STDKEY_1, SITHCONTROL_QUICKWHIP);
}

TEST(JonesQuickWhipKeyboard, EOnImp3KeepsArtifactKeyInClassicScheme)
{
    StartControls();
    JonesControlsScheme scheme;

    // The Classic scheme's artifact key on E wins in the Modern keyboard style.
    sithControl_SetModernKeyboardStyle(true);
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetDefaultScheme(&scheme, 3));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&scheme));

    ExpectKeyPress(STDKEY_E, SITHCONTROL_WSELECT14);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);

    // And it keeps working in the Classic keyboard style.
    sithControl_SetModernKeyboardStyle(false);
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&scheme));

    ExpectKeyPress(STDKEY_E, SITHCONTROL_WSELECT14);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
}

TEST(JonesQuickWhipKeyboard, EOnInventoryKeepsMenuKey)
{
    StartControls();
    sithControl_SetModernKeyboardStyle(true);

    JonesControlsScheme scheme;
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetDefaultScheme(&scheme, 4));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_AddBinding(&scheme,
        JONESCONTROL_ACTION_INTERFACE, STDKEY_E));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&scheme));

    TEST_ASSERT_TRUE(ToggleMenuBindsKey(STDKEY_E));
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT14);
}

TEST(JonesQuickWhipKeyboard, EOnActivateKeepsActivate)
{
    StartControls();
    sithControl_SetModernKeyboardStyle(true);

    JonesControlsScheme scheme;
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetDefaultScheme(&scheme, 4));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_AddBinding(&scheme,
        JONESCONTROL_ACTION_ACTIVATE, STDKEY_E));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&scheme));

    ExpectKeyPress(STDKEY_E, SITHCONTROL_ACTIVATE);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT14);
}

TEST(JonesQuickWhipKeyboard, EOnAnyOtherActionWins)
{
    StartControls();
    sithControl_SetModernKeyboardStyle(true);

    JonesControlsScheme scheme;
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetDefaultScheme(&scheme, 4));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_AddBinding(&scheme,
        JONESCONTROL_ACTION_JUMP, STDKEY_E));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&scheme));

    ExpectKeyPress(STDKEY_E, SITHCONTROL_JUMP);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
}

TEST(JonesQuickWhipKeyboard, ClassicStyleLeavesEUnboundWithoutSchemeBinding)
{
    StartControls();
    sithControl_SetModernKeyboardStyle(false);

    JonesControlsScheme scheme;
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetDefaultScheme(&scheme, 4));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&scheme));

    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(STDKEY_E));
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT14);
}

TEST(JonesQuickWhipKeyboard, SithControlDefaultBindingWinsForE)
{
    StartControls();
    sithControl_SetModernKeyboardStyle(true);

    // A binding sithControl keeps outside the scheme counts as E taken, like its defaults.
    sithControl_BindControl(SITHCONTROL_GAMESAVE, STDKEY_E, (SithControlBindFlag)0);

    JonesControlsScheme scheme;
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetDefaultScheme(&scheme, 4));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&scheme));

    ExpectKeyPress(STDKEY_E, SITHCONTROL_GAMESAVE);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
}

TEST(JonesQuickWhipKeyboard, SwitchingSchemesAndStylesLeavesTheRightBindings)
{
    StartControls();
    JonesControlsScheme modernScheme;
    JonesControlsScheme classicScheme;
    JonesControlsScheme customScheme = MakeCustomSchemeWithoutE("switchCustom");
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetDefaultScheme(&modernScheme, 4));
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetDefaultScheme(&classicScheme, 3));

    // A small helper for the expected state of E on a scheme in the Modern keyboard style.
    auto expectModernSchemeE = [&]()
    {
#ifdef J3D_QOL_IMPROVEMENTS
        TEST_ASSERT_TRUE(sithControl_IsKeyboardKeyBound(STDKEY_E));
        ExpectKeyPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
        ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT14);
#else
        TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(STDKEY_E));
        ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
        ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT14);
#endif
    };
    auto expectClassicSchemeE = [&]()
    {
        ExpectKeyPress(STDKEY_E, SITHCONTROL_WSELECT14);
        ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
    };

    sithControl_SetModernKeyboardStyle(true);

    // Modern scheme, Modern style: quick whip on E in a QOL build.
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&modernScheme));
    expectModernSchemeE();

    // Classic scheme: its artifact key keeps E, so quick whip is not added.
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&classicScheme));
    expectClassicSchemeE();

    // Custom scheme without E: quick whip comes back with no stale artifact binding.
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&customScheme));
    expectModernSchemeE();

    // Classic style removes the quick whip binding and leaves E free.
    sithControl_SetModernKeyboardStyle(false);
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&customScheme));
    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(STDKEY_E));
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_WSELECT14);

    // The Classic scheme still owns E in the Classic style.
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&classicScheme));
    expectClassicSchemeE();

    // Back to Modern: the Classic scheme still owns E, so no quick whip is added.
    sithControl_SetModernKeyboardStyle(true);
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&classicScheme));
    expectClassicSchemeE();

    // Modern scheme again binds E, and the round trip leaves no stale binding behind in Classic.
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&modernScheme));
    expectModernSchemeE();

    sithControl_SetModernKeyboardStyle(false);
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&modernScheme));
    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(STDKEY_E));
    ExpectKeyDoesNotPress(STDKEY_E, SITHCONTROL_QUICKWHIP);

    sithControl_SetModernKeyboardStyle(true);
    TEST_ASSERT_EQUAL_INT(1, JonesControlSchemes_SetActiveScheme(&customScheme));
    expectModernSchemeE();
}

static void JonesQuickWhipKeyboard_RunAllTests(void)
{
    RUN_TEST_CASE(JonesQuickWhipKeyboard, ModernSchemeBindsEToQuickWhip);
    RUN_TEST_CASE(JonesQuickWhipKeyboard, CustomSchemeWithoutEBindsEToQuickWhip);
    RUN_TEST_CASE(JonesQuickWhipKeyboard, EOnImp3KeepsArtifactKeyInClassicScheme);
    RUN_TEST_CASE(JonesQuickWhipKeyboard, EOnInventoryKeepsMenuKey);
    RUN_TEST_CASE(JonesQuickWhipKeyboard, EOnActivateKeepsActivate);
    RUN_TEST_CASE(JonesQuickWhipKeyboard, EOnAnyOtherActionWins);
    RUN_TEST_CASE(JonesQuickWhipKeyboard, ClassicStyleLeavesEUnboundWithoutSchemeBinding);
    RUN_TEST_CASE(JonesQuickWhipKeyboard, SithControlDefaultBindingWinsForE);
    RUN_TEST_CASE(JonesQuickWhipKeyboard, SwitchingSchemesAndStylesLeavesTheRightBindings);
}

extern "C" void TEST_JonesQuickWhipKeyboard_GROUP_RUNNER(void)
{
    JonesQuickWhipKeyboard_RunAllTests();
}
