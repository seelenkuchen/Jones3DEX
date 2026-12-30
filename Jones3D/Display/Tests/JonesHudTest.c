#include <unity_fixture.h>

#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesNewInventory.h>
#include <Jones3D/Display/JonesItemRowMenu.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Display/JonesReticle.h>
#include <Jones3D/Main/JonesFixedTick.h>
#include <Jones3D/Main/JonesMain.h>
#include <Jones3D/Play/jonesCog.h>
#include <Jones3D/Play/jonesInventory.h>
#include <sith/Dss/sithGamesave.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Engine/sithRender.h>
#include <sith/Gameplay/sithOverlayMap.h>
#include <sith/World/sithVoice.h>
#include <sith/World/sithWeapon.h>
#include <sith/World/sithWorld.h>
#include <sound/Sound.h>
#include <sound/Driver.h>
#include <std/General/stdWin95.h>
#include <string.h>

// Added: the HUD tests do not build the weapon wheel's game connection.
static int JonesHudTest_bWeaponWheelEnabled = 0;
static int JonesHudTest_bFixedTickEnabled = 0;
void JonesWeaponWheelGame_Reset(void)
{
}

void JonesWeaponWheelGame_LoadConfig(void)
{
}

bool JonesWeaponWheelGame_IsEnabled(void)
{
    return JonesHudTest_bWeaponWheelEnabled != 0;
}

bool JonesWeaponWheelGame_IsActive(void)
{
    return false;
}

bool JonesWeaponWheelGame_IsPadActive(void)
{
    return false;
}

void JonesItemRowGame_Reset(void)
{
}

// Added: the new inventory row's decision and session stubs for the original inventory tests.
static int JonesHudTest_bNewInventoryEnabled = 0;
void JonesNewInventory_LoadConfig(void)
{
}

bool JonesNewInventory_IsEnabled(void)
{
    return JonesHudTest_bNewInventoryEnabled != 0;
}

void JonesNewInventory_SetEnabled(bool bEnabled)
{
    JonesHudTest_bNewInventoryEnabled = bEnabled ? 1 : 0;
}

bool JonesNewInventory_ShouldUse(bool bEnabled, bool bWeaponWheelEnabled,
    bool bFixedTickEnabled, JonesNewInventoryDevice opener,
    bool bModernKeyboardStyle, bool bModernGamepadStyle)
{
    return bEnabled && bWeaponWheelEnabled && bFixedTickEnabled
        && ((opener == JONESNEWINVENTORY_DEVICE_KEYBOARD && bModernKeyboardStyle)
            || (opener == JONESNEWINVENTORY_DEVICE_GAMEPAD && bModernGamepadStyle));
}

static int JonesHudTest_numRowOpen;
static int JonesHudTest_numRowReset;
static int JonesHudTest_numRowCloseRequests;
static int JonesHudTest_bRowActive;
void JonesItemRowMenu_Reset(void)
{
    ++JonesHudTest_numRowReset;
    JonesHudTest_bRowActive = 0;
}

void JonesItemRowMenu_Open(void)
{
    ++JonesHudTest_numRowOpen;
    JonesHudTest_bRowActive = 1;
}

bool JonesItemRowMenu_IsActive(void)
{
    return JonesHudTest_bRowActive != 0;
}

bool JonesItemRowMenu_IsOpen(void)
{
    return JonesHudTest_bRowActive != 0;
}

bool JonesItemRowMenu_IsClosing(void)
{
    return false;
}

void JonesItemRowMenu_RequestClose(void)
{
    ++JonesHudTest_numRowCloseRequests;
}

void JonesItemRowMenu_UpdateFrame(void)
{
}

const JonesItemRow* JonesItemRowMenu_GetRow(void)
{
    return NULL;
}

const JonesItemRowHeader* JonesItemRowMenu_GetHeader(void)
{
    return NULL;
}

bool JonesFixedTick_IsEnabled(void)
{
    return JonesHudTest_bFixedTickEnabled != 0;
}

// Exercise the actual channel allocator, pause clock and fades. Only backend
// buffers and time are synthetic; the regression does not need a sound device.
typedef struct JonesHudTestBuffer
{
    int bAllocated;
    int bPlaying;
    float volume;
} JonesHudTestBuffer;

static JonesHudTestBuffer JonesHudTest_aBuffers[4];
static uint32_t JonesHudTest_msecTime;
static unsigned JonesHudTest_numCreates;
static unsigned JonesHudTest_numReleases;
static unsigned JonesHudTest_numResumes;
static int JonesHudTest_failCreate;
static int JonesHudTest_bGamePaused;
static int JonesHudTest_bThemeOwnedAtResume;
static float JonesHudTest_themeVolumeAfterResume;
static int JonesHudTest_bMenuVisible;
static int JonesHudTest_bCutsceneMode;
static int JonesHudTest_bEnableGamesave;
static int JonesHudTest_dialogResult;
static size_t JonesHudTest_playerNum;
static tSysWindow J3DAPI JonesHudTest_GetWindow(void);
static void JonesHudTest_CloseRestore(void);
static SithThing JonesHudTest_playerThing;
static SithThing* JonesHudTest_pPlayerThing;
static SithPlayer JonesHudTest_player;
static SithInventoryType JonesHudTest_aInventoryTypes[SITHINVENTORY_MAXTYPES];

// Added: call-order recorder. The HUD must end the fixed-tick draw pose before it changes the
// simulation, and re-capture the snapshots after it, because the paused menu never ticks (the raft
// deploy softlock), so record EndDraw, the simulation calls and SyncToSimulation in order.
enum
{
    JonesHudTest_Call_EndDraw,
    JonesHudTest_Call_ActivateItem,
    JonesHudTest_Call_SelectWeapon,
    JonesHudTest_Call_SyncToSimulation,
    JonesHudTest_Call_GamesaveSave,
    JonesHudTest_Call_GamesaveProcess,
};

static size_t JonesHudTest_aCallLog[8];
static size_t JonesHudTest_numCalls;
static int JonesHudTest_bAllowActivate;
static int JonesHudTest_activateResult;
static int JonesHudTest_bWeaponMounting;
static int JonesHudTest_selectedWeaponId;
static int JonesHudTest_exitDialogResult;
static int JonesHudTest_bAllowGameOverDialog;
static int JonesHudTest_numGameOverDialogs;
static int JonesHudTest_bAllowCloseWindow;
static int JonesHudTest_numCloseWindowCalls;
static int JonesHudTest_bAllowReticleUpdate;
static int JonesHudTest_bAllowResetStatisticsGameTime;
static int JonesHudTest_bAllowPauseGame;
static int JonesHudTest_bAllowReticlePause;

static void JonesHudTest_LogCall(size_t call)
{
    TEST_ASSERT_TRUE(JonesHudTest_numCalls < STD_ARRAYLEN(JonesHudTest_aCallLog));
    JonesHudTest_aCallLog[JonesHudTest_numCalls++] = call;
}

static uint32_t JonesHudTest_GetTimeMsec(void);
static int JonesHudTest_Use3DCaps(void);
static tSysSoundBuffer* J3DAPI JonesHudTest_CreateAndPlay(size_t sampleRate, size_t sampleBits, size_t numChannels, const uint8_t* pData, size_t dataSize, tSoundChannelFlag* pFlags, tSysSoundBuffer* pBuffer);
static void J3DAPI JonesHudTest_Release(tSysSoundBuffer* pBuffer);
static void J3DAPI JonesHudTest_Play(tSysSoundBuffer* pBuffer, int bLoop);
static void J3DAPI JonesHudTest_Stop(tSysSoundBuffer* pBuffer);
static void J3DAPI JonesHudTest_SetVolume(tSysSoundBuffer* pBuffer, float volume);
static float J3DAPI JonesHudTest_GetVolume(tSysSoundBuffer* pBuffer);
static void J3DAPI JonesHudTest_SetPan(tSysSoundBuffer* pBuffer, float pan);
static void J3DAPI JonesHudTest_SetFrequency(tSysSoundBuffer* pBuffer, float frequency);

#define SoundDriver_GetTimeMsec JonesHudTest_GetTimeMsec
#define SoundDriver_Use3DCaps JonesHudTest_Use3DCaps
#define SoundDriver_CreateAndPlay JonesHudTest_CreateAndPlay
#define SoundDriver_Release JonesHudTest_Release
#define SoundDriver_Play JonesHudTest_Play
#define SoundDriver_Stop JonesHudTest_Stop
#define SoundDriver_SetVolume JonesHudTest_SetVolume
#define SoundDriver_GetVolume JonesHudTest_GetVolume
#define SoundDriver_SetPan JonesHudTest_SetPan
#define SoundDriver_SetFrequency JonesHudTest_SetFrequency
#include "../../../Libs/sound/Sound.c"
// The mixer includes the local player number in channel GUIDs. Keep it local on
// both backends, irrespective of the executable load address.
#undef sithPlayer_g_playerNum
#define sithPlayer_g_playerNum JonesHudTest_playerNum
#include "../../../Libs/sith/Devices/sithSoundMixer.c"

// Keep the world state local to this executable instead of linking the application layer.
#undef sithPlayer_g_pLocalPlayerThing
#define sithPlayer_g_pLocalPlayerThing JonesHudTest_pPlayerThing
#undef sithInventory_g_aTypes
#define sithInventory_g_aTypes JonesHudTest_aInventoryTypes
#undef jonesCog_g_bMenuVisible
#define jonesCog_g_bMenuVisible JonesHudTest_bMenuVisible
#undef sithPlayerControls_g_bCutsceneMode
#define sithPlayerControls_g_bCutsceneMode JonesHudTest_bCutsceneMode
#undef jonesCog_g_bEnableGamesave
#define jonesCog_g_bEnableGamesave JonesHudTest_bEnableGamesave
#define stdWin95_GetWindow JonesHudTest_GetWindow
#define sithGamesave_CloseRestore JonesHudTest_CloseRestore
// Added: Save and quit writes the save from inside the fixed-tick draw bracket; record the save calls
// so the test can check the draw pose ends before them.
static int J3DAPI JonesHudTest_GamesaveSave(const char* pFilename, int bOverwrite)
{
    TEST_ASSERT_EQUAL_STRING("exit.nds", pFilename);
    TEST_ASSERT_EQUAL_INT(1, bOverwrite);
    JonesHudTest_LogCall(JonesHudTest_Call_GamesaveSave);
    return 0;
}
// Added: non-static so the separately compiled JonesGamesaveStep.c can call the stub.
int JonesHudTest_GamesaveProcess(void)
{
    JonesHudTest_LogCall(JonesHudTest_Call_GamesaveProcess);
    return 0;
}
#define sithGamesave_Save JonesHudTest_GamesaveSave
#define sithGamesave_Process JonesHudTest_GamesaveProcess
// By default every key reads as pressed. A test that needs one control sets the only pressed key or
// axis id; (size_t)-1 restores the default.
#define JONESHUDTEST_ANY_CONTROL ((size_t)-1)
static size_t JonesHudTest_pressedKeyId  = JONESHUDTEST_ANY_CONTROL;
static size_t JonesHudTest_rawAxisId    = (size_t)-1;
static int JonesHudTest_rawAxisValue;
static int JonesHudTest_bModernStyle;
static int J3DAPI JonesHudTest_ReadKey(size_t keyId, int* pNumPressed)
{
    if ( JonesHudTest_pressedKeyId != JONESHUDTEST_ANY_CONTROL && keyId != JonesHudTest_pressedKeyId )
    {
        return 0;
    }

    *pNumPressed = 1;
    return 1;
}
static int J3DAPI JonesHudTest_ReadAxisRaw(size_t axis)
{
    return axis == JonesHudTest_rawAxisId ? JonesHudTest_rawAxisValue : 0;
}
static size_t J3DAPI JonesHudTest_GetNumJoysticks(void)
{
    return 1;
}
static bool J3DAPI JonesHudTest_IsModernGamepadStyle(void)
{
    return JonesHudTest_bModernStyle != 0;
}
static bool J3DAPI JonesHudTest_IsModernKeyboardStyle(void)
{
    return JonesHudTest_bModernStyle != 0;
}
#define stdControl_ReadKey JonesHudTest_ReadKey
#define stdControl_ReadAxisRaw JonesHudTest_ReadAxisRaw
#define stdControl_GetNumJoysticks JonesHudTest_GetNumJoysticks
// No walk or turn function is bound in this executable; the menu directions come only from the
// Modern D-pad and stick reading.
static int J3DAPI JonesHudTest_GetControlKey(SithControlFunction functionId, int* pState)
{
    J3D_UNUSED(functionId);
    if ( pState )
    {
        *pState = 0;
    }
    return 0;
}
#define sithControl_IsModernGamepadStyle JonesHudTest_IsModernGamepadStyle
#define sithControl_IsModernKeyboardStyle JonesHudTest_IsModernKeyboardStyle
#define sithControl_GetKey JonesHudTest_GetControlKey
// Added: menu weapon selection reaches the simulation through sithWeapon; record the calls instead
// of running the real selection without a world, so the draw-pose ordering can be checked.
static int J3DAPI JonesHudTest_IsMountingWeapon(const SithThing* pThing)
{
    TEST_ASSERT_EQUAL_PTR(JonesHudTest_pPlayerThing, pThing);
    return JonesHudTest_bWeaponMounting;
}
static int J3DAPI JonesHudTest_SelectWeapon(SithThing* pThing, SithWeaponId weaponId)
{
    TEST_ASSERT_EQUAL_PTR(JonesHudTest_pPlayerThing, pThing);
    JonesHudTest_selectedWeaponId = (int)weaponId;
    JonesHudTest_LogCall(JonesHudTest_Call_SelectWeapon);
    return 1;
}
#define sithWeapon_IsMountingWeapon JonesHudTest_IsMountingWeapon
#define sithWeapon_SelectWeapon JonesHudTest_SelectWeapon

// Added: recorded call order of the inventory open and close steps, and controlled map/voice/
// weapon-deselect state for the new row tests.
enum
{
    JonesHudTest_Order_Thumbnail,
    JonesHudTest_Order_MapToggle,
    JonesHudTest_Order_ResetMouse,
    JonesHudTest_Order_Pause,
    JonesHudTest_Order_ReticlePause,
    JonesHudTest_Order_CloseRestore,
    JonesHudTest_Order_Resume,
    JonesHudTest_Order_ReticleResume,
    JonesHudTest_Order_Voice,
    JonesHudTest_Order_DeselectWeapon,
};
static size_t JonesHudTest_aOrderLog[64];
static size_t JonesHudTest_numOrderCalls;
static int JonesHudTest_bMapVisible;
static int JonesHudTest_numVoiceCalls;
static int JonesHudTest_numDeselectCalls;

static void JonesHudTest_LogOrder(size_t event)
{
    TEST_ASSERT_TRUE(JonesHudTest_numOrderCalls < STD_ARRAYLEN(JonesHudTest_aOrderLog));
    JonesHudTest_aOrderLog[JonesHudTest_numOrderCalls++] = event;
}

static void J3DAPI JonesHudTest_SetThumbnailImage(tVBuffer* pVBuffer)
{
    J3D_UNUSED(pVBuffer);
    JonesHudTest_LogOrder(JonesHudTest_Order_Thumbnail);
}

static void JonesHudTest_ResetMousePos(void)
{
    JonesHudTest_LogOrder(JonesHudTest_Order_ResetMouse);
}

static int JonesHudTest_IsMapVisible(void)
{
    return JonesHudTest_bMapVisible;
}

static int JonesHudTest_ToggleMap(void)
{
    JonesHudTest_bMapVisible = !JonesHudTest_bMapVisible;
    JonesHudTest_LogOrder(JonesHudTest_Order_MapToggle);
    return 1;
}

static int J3DAPI JonesHudTest_PlayThingVoice(SithThing* pThing, tSoundHandle hSnd, float volume)
{
    J3D_UNUSED(pThing);
    J3D_UNUSED(hSnd);
    J3D_UNUSED(volume);
    ++JonesHudTest_numVoiceCalls;
    JonesHudTest_LogOrder(JonesHudTest_Order_Voice);
    return 1;
}

static void J3DAPI JonesHudTest_DeselectWeapon(SithThing* pThing)
{
    J3D_UNUSED(pThing);
    ++JonesHudTest_numDeselectCalls;
    JonesHudTest_LogOrder(JonesHudTest_Order_DeselectWeapon);
}

static uint32_t JonesHudTest_BackBufferWidth = 640u;
static uint32_t JonesHudTest_BackBufferHeight = 480u;
static void JonesHudTest_GetBackBufferSize(uint32_t* pWidth, uint32_t* pHeight)
{
    *pWidth  = JonesHudTest_BackBufferWidth;
    *pHeight = JonesHudTest_BackBufferHeight;
}

#define sithGamesave_SetThumbnailImage JonesHudTest_SetThumbnailImage
#define stdControl_ResetMousePos JonesHudTest_ResetMousePos
#define sithOverlayMap_IsMapVisible JonesHudTest_IsMapVisible
#define sithOverlayMap_ToggleMap JonesHudTest_ToggleMap
#define sithVoice_PlayThingVoice JonesHudTest_PlayThingVoice
#define sithWeapon_DeselectWeapon JonesHudTest_DeselectWeapon
#define stdDisplay_GetBackBufferSize JonesHudTest_GetBackBufferSize
#define stdPlatform_GetTimeMsec JonesHudTest_GetTimeMsec
#ifndef JONESHUD_TEST_SOURCE
#define JONESHUD_TEST_SOURCE "../JonesHud.c"
#endif
#include JONESHUD_TEST_SOURCE

// The game module still owns these globals; the test only links the libraries.
int jonesCog_g_bShowHealthHUD;
int jonesCog_g_dword_17EFFCC;
char JonesMain_g_aErrorBuffer[1024];

static tHostServices JonesHudTest_hostServices;
static tSoundChannel JonesHudTest_aChannels[4];
static SoundInfo JonesHudTest_soundInfo;
static uint8_t JonesHudTest_aSoundData[32];
static JonesHudMenuItem JonesHudTest_aItems[JONESHUD_MAX_MENU_ITEMS];

static uint32_t JonesHudTest_GetTimeMsec(void)
{
    return JonesHudTest_msecTime;
}

static int JonesHudTest_Use3DCaps(void)
{
    return 0;
}

static tSysSoundBuffer* J3DAPI JonesHudTest_CreateAndPlay(size_t sampleRate, size_t sampleBits, size_t numChannels, const uint8_t* pData, size_t dataSize, tSoundChannelFlag* pFlags, tSysSoundBuffer* pBuffer)
{
    J3D_UNUSED(pBuffer);
    TEST_ASSERT_EQUAL_UINT(11025, sampleRate);
    TEST_ASSERT_EQUAL_UINT(16, sampleBits);
    TEST_ASSERT_EQUAL_UINT(1, numChannels);
    TEST_ASSERT_EQUAL_PTR(JonesHudTest_aSoundData, pData);
    TEST_ASSERT_EQUAL_UINT(sizeof(JonesHudTest_aSoundData), dataSize);
    TEST_ASSERT_EQUAL_UINT(SOUND_CHANNEL_PLAYING | SOUND_CHANNEL_PLAYONCE, *pFlags);
    ++JonesHudTest_numCreates;
    if ( JonesHudTest_failCreate )
    {
        return NULL;
    }
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesHudTest_aBuffers); ++i )
    {
        if ( !JonesHudTest_aBuffers[i].bAllocated )
        {
            JonesHudTest_aBuffers[i].bAllocated = 1;
            JonesHudTest_aBuffers[i].bPlaying = 1;
            return (tSysSoundBuffer*)&JonesHudTest_aBuffers[i];
        }
    }
    TEST_FAIL_MESSAGE("Unexpected extra menu sound buffer");
}

static void J3DAPI JonesHudTest_Release(tSysSoundBuffer* pBuffer)
{
    if ( pBuffer )
    {
        JonesHudTestBuffer* pFake = (JonesHudTestBuffer*)pBuffer;
        TEST_ASSERT_TRUE(pFake->bAllocated);
        pFake->bAllocated = 0;
        pFake->bPlaying = 0;
        ++JonesHudTest_numReleases;
    }
}

static void J3DAPI JonesHudTest_Play(tSysSoundBuffer* pBuffer, int bLoop)
{
    TEST_ASSERT_NOT_NULL(pBuffer);
    TEST_ASSERT_FALSE(bLoop);
    ((JonesHudTestBuffer*)pBuffer)->bPlaying = 1;
}

static void J3DAPI JonesHudTest_Stop(tSysSoundBuffer* pBuffer)
{
    TEST_ASSERT_NOT_NULL(pBuffer);
    ((JonesHudTestBuffer*)pBuffer)->bPlaying = 0;
}

static void J3DAPI JonesHudTest_SetVolume(tSysSoundBuffer* pBuffer, float volume)
{
    TEST_ASSERT_NOT_NULL(pBuffer);
    // Retain the requested value so an extrapolated fade above 100% is visible.
    ((JonesHudTestBuffer*)pBuffer)->volume = volume;
}

static float J3DAPI JonesHudTest_GetVolume(tSysSoundBuffer* pBuffer)
{
    TEST_ASSERT_NOT_NULL(pBuffer);
    return ((JonesHudTestBuffer*)pBuffer)->volume;
}

static void J3DAPI JonesHudTest_SetPan(tSysSoundBuffer* pBuffer, float pan)
{
    TEST_ASSERT_NOT_NULL(pBuffer);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, pan);
}

static void J3DAPI JonesHudTest_SetFrequency(tSysSoundBuffer* pBuffer, float frequency)
{
    J3D_UNUSED(pBuffer); J3D_UNUSED(frequency);
    TEST_FAIL_MESSAGE("Menu theme must not alter pitch");
}

static int J3DAPI JonesHudTest_Log(const char* pFormat, ...)
{
    J3D_UNUSED(pFormat);
    return 0;
}

void JonesMain_ResumeGame(void)
{
    JonesHudTest_LogOrder(JonesHudTest_Order_Resume);
    if ( JonesHudTest_bGamePaused )
    {
        // Observe ordering at the application boundary, before Sound_Resume can
        // rewind its clock and resume the previously paused world channels.
        JonesHudTest_bThemeOwnedAtResume |= Sound_GetChannelBySoundHandle(1234u) != NULL;
        ++JonesHudTest_numResumes;
        Sound_Resume();
        Sound_UpdateFades();
        tSoundChannel* pTheme = Sound_GetChannelBySoundHandle(1234u);
        JonesHudTest_themeVolumeAfterResume = pTheme ? JonesHudTest_GetVolume(pTheme->pDSoundBuffer) : 0.0f;
        JonesHudTest_bGamePaused = 0;
    }
}

static void JonesHudTest_CloseRestore(void)
{
    JonesHudTest_LogOrder(JonesHudTest_Order_CloseRestore);
}

static tSysWindow J3DAPI JonesHudTest_GetWindow(void)
{
    return NULL;
}

void JonesReticle_Resume(void)
{
    JonesHudTest_LogOrder(JonesHudTest_Order_ReticleResume);
}

void JonesReticle_Close(void)
{
}

void jonesConfig_Shutdown(void)
{
}

void jonesInventory_Close(void)
{
}

// Added: the fixed tick module lives in the application layer, which this test does not link.
// Record the call; the draw-pose tests assert the HUD ends the drawn pose before simulation changes.
void JonesFixedTick_EndDraw(void)
{
    JonesHudTest_LogCall(JonesHudTest_Call_EndDraw);
}

void JonesFixedTick_SyncToSimulation(void)
{
    JonesHudTest_LogCall(JonesHudTest_Call_SyncToSimulation);
}

// Unused application paths fail if reached. The complete module is compiled so
// private menu state remains production-owned without adding a test API.
int jonesConfig_Startup(void)
{
    TEST_FAIL_MESSAGE("Unexpected config startup");
}

int J3DAPI jonesConfig_ShowMessageDialog(tSysWindow h, const char* a, const char* b, int c)
{
    J3D_UNUSED(h);
    J3D_UNUSED(a);
    J3D_UNUSED(b);
    J3D_UNUSED(c);
    TEST_FAIL_MESSAGE("Unexpected message dialog");
}

int J3DAPI jonesConfig_GetSaveGameFilePath(tSysWindow h, char* p)
{
    J3D_UNUSED(h);
    J3D_UNUSED(p);
    TEST_FAIL_MESSAGE("Unexpected save dialog");
}

int J3DAPI jonesConfig_GetLoadGameFilePath(tSysWindow h, char* p)
{
    TEST_ASSERT_NULL(h);
    TEST_ASSERT_TRUE(JonesHudTest_bGamePaused);
    TEST_ASSERT_EQUAL_INT(1, Sound_pausedRefCount);
    TEST_ASSERT_NOT_NULL(Sound_GetChannelBySoundHandle(1234u));
    JonesHudTest_msecTime += 30000;
    if ( JonesHudTest_dialogResult == 1 )
    {
        memcpy(p, "test.nds", sizeof("test.nds"));
    }
    return JonesHudTest_dialogResult;
}

int J3DAPI jonesConfig_ShowGamePlayOptions(tSysWindow h)
{
    J3D_UNUSED(h);
    TEST_FAIL_MESSAGE("Unexpected gameplay dialog");
}

int J3DAPI jonesConfig_ShowControlOptions(tSysWindow h)
{
    J3D_UNUSED(h);
    TEST_FAIL_MESSAGE("Unexpected controls dialog");
}

int J3DAPI jonesConfig_ShowDisplaySettingsDialog(tSysWindow h, StdDisplayEnvironment* e, JonesDisplaySettings* s)
{
    J3D_UNUSED(h);
    J3D_UNUSED(e);
    J3D_UNUSED(s);
    TEST_FAIL_MESSAGE("Unexpected display dialog");
}

int J3DAPI jonesConfig_ShowSoundSettingsDialog(tSysWindow h, JonesSoundSettings* s)
{
    J3D_UNUSED(h);
    J3D_UNUSED(s);
    TEST_FAIL_MESSAGE("Unexpected sound dialog");
}

int J3DAPI jonesConfig_ShowGameOverDialog(tSysWindow h, char* p, tSoundHandle s, tSoundChannelHandle* c)
{
    J3D_UNUSED(h);
    J3D_UNUSED(p);
    J3D_UNUSED(s);
    J3D_UNUSED(c);
    if ( !JonesHudTest_bAllowGameOverDialog )
    {
        TEST_FAIL_MESSAGE("Unexpected gameover dialog");
    }
    ++JonesHudTest_numGameOverDialogs;
    return 2;
}

int J3DAPI jonesConfig_ShowStatisticsDialog(tSysWindow h, SithGameStatistics* p)
{
    J3D_UNUSED(h);
    J3D_UNUSED(p);
    TEST_FAIL_MESSAGE("Unexpected statistics dialog");
}

int J3DAPI jonesConfig_ShowLevelCompletedDialog(tSysWindow h, int* pBalance, int* apItemsState, int a4, int elapsedTime, int qiPoints, int numFoundTrasures, int foundTrasureValue, int totalTreasureValue)
{
    J3D_UNUSED(h);
    J3D_UNUSED(pBalance);
    J3D_UNUSED(apItemsState);
    J3D_UNUSED(a4);
    J3D_UNUSED(elapsedTime);
    J3D_UNUSED(qiPoints);
    J3D_UNUSED(numFoundTrasures);
    J3D_UNUSED(foundTrasureValue);
    J3D_UNUSED(totalTreasureValue);
    TEST_FAIL_MESSAGE("Unexpected completed dialog");
}

int J3DAPI jonesConfig_ShowExitGameDialog(tSysWindow h, char* p)
{
    J3D_UNUSED(h);
    if ( !JonesHudTest_exitDialogResult )
    {
        TEST_FAIL_MESSAGE("Unexpected exit dialog");
    }

    if ( JonesHudTest_exitDialogResult == 1187 )
    {
        memcpy(p, "exit.nds", sizeof("exit.nds"));
    }
    return JonesHudTest_exitDialogResult;
}

void jonesConfig_UpdateCurrentLevelNum(void)
{
    TEST_FAIL_MESSAGE("Unexpected level update");
}

void JonesReticle_Open(void)
{
    TEST_FAIL_MESSAGE("Unexpected reticle open");
}

void J3DAPI JonesReticle_Update(float deltaTime)
{
    J3D_UNUSED(deltaTime);
    if ( !JonesHudTest_bAllowReticleUpdate )
    {
        TEST_FAIL_MESSAGE("Unexpected reticle update");
    }
}

void JonesReticle_Render(void)
{
    TEST_FAIL_MESSAGE("Unexpected reticle render");
}

void JonesReticle_Pause(void)
{
    if ( !JonesHudTest_bAllowReticlePause )
    {
        TEST_FAIL_MESSAGE("Unexpected reticle pause");
    }
    JonesHudTest_LogOrder(JonesHudTest_Order_ReticlePause);
}

int JonesMain_HasStarted(void)
{
    return 1;
}

void JonesMain_PauseGame(void)
{
    if ( !JonesHudTest_bAllowPauseGame )
    {
        TEST_FAIL_MESSAGE("Unexpected application pause");
    }
    JonesHudTest_LogOrder(JonesHudTest_Order_Pause);
    if ( !JonesHudTest_bGamePaused )
    {
        Sound_Pause();
        JonesHudTest_bGamePaused = 1;
    }
}

int JonesMain_ProcessGamesaveState(void)
{
    TEST_FAIL_MESSAGE("Unexpected gamesave processing");
}

size_t JonesMain_GetCurrentLevelNum(void)
{
    TEST_FAIL_MESSAGE("Unexpected level query");
}

StdDisplayEnvironment* JonesMain_GetDisplayEnvironment(void)
{
    TEST_FAIL_MESSAGE("Unexpected display query");
}

JonesDisplaySettings* JonesMain_GetDisplaySettings(void)
{
    TEST_FAIL_MESSAGE("Unexpected settings query");
}

int JonesMain_CloseWindow(void)
{
    if ( !JonesHudTest_bAllowCloseWindow )
    {
        TEST_FAIL_MESSAGE("Unexpected window close");
    }
    ++JonesHudTest_numCloseWindowCalls;
    return 0;
}

void JonesMain_RefreshDisplayDevice(void)
{
    TEST_FAIL_MESSAGE("Unexpected display refresh");
}

// Added: JonesHud_Close drops the flat item icons; this test does not build them.
void JonesHudIcons_Invalidate(void)
{
}

void JonesHudIcons_RequestRow(void)
{
}

void J3DAPI JonesMain_LogErrorToFile(const char* p)
{
    J3D_UNUSED(p);
    TEST_FAIL_MESSAGE("Unexpected application error");
}

void J3DAPI jonesCog_StartCutscene(SithCog* c)
{
    J3D_UNUSED(c);
    TEST_FAIL_MESSAGE("Unexpected cutscene");
}

void J3DAPI jonesCog_ToggleInterface(SithCog* c)
{
    J3D_UNUSED(c);
    TEST_FAIL_MESSAGE("Unexpected interface toggle");
}

int jonesInventory_Open(void)
{
    TEST_FAIL_MESSAGE("Unexpected inventory open");
}

int J3DAPI jonesInventory_ActivateItem(SithThing* p, int i)
{
    J3D_UNUSED(i);
    JonesHudTest_LogCall(JonesHudTest_Call_ActivateItem);
    if ( !JonesHudTest_bAllowActivate )
    {
        TEST_FAIL_MESSAGE("Unexpected inventory activation");
    }

    TEST_ASSERT_EQUAL_PTR(JonesHudTest_pPlayerThing, p);
    return JonesHudTest_activateResult;
}

int J3DAPI jonesInventory_UseItem(SithThing* p, unsigned i)
{
    J3D_UNUSED(p);
    J3D_UNUSED(i);
    TEST_FAIL_MESSAGE("Unexpected inventory use");
}

int jonesInventory_ResetGameStatistics(void)
{
    TEST_FAIL_MESSAGE("Unexpected statistics reset");
}

void jonesInventory_UpdateSolvedHintsStatistics(void)
{
    TEST_FAIL_MESSAGE("Unexpected hints update");
}

int jonesInventory_GetTotalIQPoints(void)
{
    TEST_FAIL_MESSAGE("Unexpected IQ query");
}

void jonesInventory_AdvanceFoundTreasuresStatistics(void)
{
    TEST_FAIL_MESSAGE("Unexpected treasures update");
}

void J3DAPI jonesInventory_UpdateGameTimeStatistics(uint32_t t)
{
    J3D_UNUSED(t);
    TEST_FAIL_MESSAGE("Unexpected game time statistics");
}

void jonesInventory_ResetStatisticsGameTime(void)
{
    if ( !JonesHudTest_bAllowResetStatisticsGameTime )
    {
        TEST_FAIL_MESSAGE("Unexpected statistics reset");
    }
}

const char* J3DAPI jonesString_GetString(const char* p)
{
    J3D_UNUSED(p);
    TEST_FAIL_MESSAGE("Unexpected localization query");
}

bool JonesHudSys_IsProcessRunning(tSysHandle hProcess)
{
    J3D_UNUSED(hProcess);
    TEST_FAIL_MESSAGE("Unexpected process query");
}

tSysHandle J3DAPI JonesHud_OpenHelp(tSysHandle process)
{
    J3D_UNUSED(process);
    TEST_FAIL_MESSAGE("Unexpected help");
}

static void JonesHudTest_OpenMenu(void)
{
    if ( !JonesHudTest_bGamePaused )
    {
        Sound_Pause();
        JonesHudTest_bGamePaused = 1;
    }
    JonesHud_MenuOpen();
    TEST_ASSERT_TRUE(JonesHud_hudState & 0x01);
    // Finish the root's opening translation before asking the menu to close.
    JonesHudTest_msecTime += 101;
    JonesHud_msecTime = JonesHudTest_msecTime;
    JonesHud_UpdateItem(JonesHud_pMenuItemLinkedList);
}

static void JonesHudTest_FinishClose(void)
{
    JonesHudTest_msecTime += 1000;
    JonesHud_msecTime = JonesHudTest_msecTime;
    JonesHud_UpdateItem(JonesHud_pMenuItemLinkedList);
    TEST_ASSERT_EQUAL_INT(0, JonesHud_hudState);
    TEST_ASSERT_FALSE(JonesHudTest_bGamePaused);
    TEST_ASSERT_EQUAL_UINT(SOUND_INVALIDHANDLE, JonesHud_hSndChannelMusic);
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(0.0f, JonesHudTest_themeVolumeAfterResume, "Menu theme must be inaudible after the sound clock resumes");
    TEST_ASSERT_FALSE_MESSAGE(JonesHudTest_bThemeOwnedAtResume, "Menu theme must be released before gameplay sound resumes");
    Sound_UpdateFades();
    TEST_ASSERT_NULL(Sound_GetChannelBySoundHandle(1234u));
}

TEST_GROUP(JonesHud);

TEST_SETUP(JonesHud)
{
    memset(JonesHudTest_aBuffers, 0, sizeof(JonesHudTest_aBuffers));
    memset(JonesHudTest_aChannels, 0, sizeof(JonesHudTest_aChannels));
    memset(JonesHudTest_aItems, 0, sizeof(JonesHudTest_aItems));
    memset(JonesHudTest_aInventoryTypes, 0, sizeof(JonesHudTest_aInventoryTypes));
    memset(&JonesHudTest_playerThing, 0, sizeof(JonesHudTest_playerThing));
    memset(&JonesHudTest_player, 0, sizeof(JonesHudTest_player));
    memset(&JonesHudTest_hostServices, 0, sizeof(JonesHudTest_hostServices));
    JonesHudTest_hostServices.pStatusPrint = JonesHudTest_Log;
    JonesHudTest_hostServices.pMessagePrint = JonesHudTest_Log;
    JonesHudTest_hostServices.pWarningPrint = JonesHudTest_Log;
    JonesHudTest_hostServices.pErrorPrint = JonesHudTest_Log;
    JonesHudTest_hostServices.pDebugPrint = JonesHudTest_Log;
    Sound_pHS = &JonesHudTest_hostServices;
    Sound_TestSetChannels(JonesHudTest_aChannels, STD_ARRAYLEN(JonesHudTest_aChannels));
    Sound_TestSetOpenState();
    memset(&JonesHudTest_soundInfo, 0, sizeof(JonesHudTest_soundInfo));
    JonesHudTest_soundInfo.hSnd = 1234u;
    JonesHudTest_soundInfo.sampleRate = 11025;
    JonesHudTest_soundInfo.sempleBitSize = 16;
    JonesHudTest_soundInfo.numChannels = 1;
    JonesHudTest_soundInfo.dataSize = sizeof(JonesHudTest_aSoundData);
    Sound_TestSetSoundBank(0, &JonesHudTest_soundInfo, 1, JonesHudTest_aSoundData, sizeof(JonesHudTest_aSoundData));
    memset(Sound_aFades, 0, sizeof(Sound_aFades));
    Sound_pausedRefCount = 0;
    Sound_msecElapsed = 0;
    Sound_handleEntropy = 3;
    Sound_maxVolume = 0.8f;
    sithSoundMixer_bStartup = true;
    sithSoundMixer_channelGUIDSeed = 0;
    JonesHudTest_msecTime = JonesHud_msecTime = 1000;
    JonesHudTest_numCreates = JonesHudTest_numReleases = JonesHudTest_numResumes = 0;
    JonesHudTest_themeVolumeAfterResume = 0.0f;
    JonesHudTest_failCreate = JonesHudTest_bGamePaused = JonesHudTest_bThemeOwnedAtResume = 0;
    JonesHudTest_bMenuVisible = 1;
    JonesHudTest_bCutsceneMode = 0;
    JonesHudTest_bEnableGamesave = 1;
    JonesHudTest_dialogResult = 2;
    JonesHudTest_playerNum = 0;
    JonesHudTest_numCalls = 0;
    JonesHudTest_bAllowActivate = 0;
    JonesHudTest_activateResult = 0;
    JonesHudTest_bWeaponMounting = 0;
    JonesHudTest_exitDialogResult = 0;
    JonesHudTest_selectedWeaponId = -1;
    JonesHud_selectedWeaponID = -1;
    JonesHudTest_bModernStyle = 0;
    JonesHudTest_bNewInventoryEnabled = 0;
    JonesHudTest_bWeaponWheelEnabled = 0;
    JonesHudTest_bFixedTickEnabled = 0;
    JonesHudTest_numRowOpen = 0;
    JonesHudTest_numRowReset = 0;
    JonesHudTest_numRowCloseRequests = 0;
    JonesHudTest_bRowActive = 0;
    JonesHudTest_numOrderCalls = 0;
    JonesHudTest_bMapVisible = 0;
    JonesHudTest_numVoiceCalls = 0;
    JonesHudTest_numDeselectCalls = 0;
    JonesHudTest_bAllowGameOverDialog = 0;
    JonesHudTest_numGameOverDialogs = 0;
    JonesHudTest_bAllowCloseWindow = 0;
    JonesHudTest_numCloseWindowCalls = 0;
    JonesHudTest_bAllowReticleUpdate = 0;
    JonesHudTest_bAllowResetStatisticsGameTime = 0;
    JonesHudTest_bAllowPauseGame = 0;
    JonesHudTest_bAllowReticlePause = 0;
    sithRender_SetPauseFadeEnabled(true);
    JonesHudTest_BackBufferWidth = 640u;
    JonesHudTest_BackBufferHeight = 480u;
    JonesHudTest_pPlayerThing = &JonesHudTest_playerThing;
    JonesHudTest_playerThing.thingInfo.actorInfo.pPlayer = &JonesHudTest_player;
    memset(JonesHud_apMenuItems, 0, sizeof(JonesHud_apMenuItems));
    memset(JonesHud_aSoundFxHandles, 0, sizeof(JonesHud_aSoundFxHandles));
    // Only the system column is needed; all of its authored entries exist.
    for ( int i = JONESHUD_MENU_IQ; i <= JONESHUD_MENU_EXIT; ++i )
    {
        JonesHudTest_aItems[i].id = i;
        JonesHudTest_aItems[i].inventoryID = -1;
        JonesHud_apMenuItems[i] = &JonesHudTest_aItems[i];
    }
    JonesHud_aSoundFxHandles[0] = 1234u;
    JonesHud_hSndChannelMusic = SOUND_INVALIDHANDLE;
    JonesHud_bMenuMusicEnabled = true;
    JonesHud_menuMusicVolume = 0.55f;
    JonesHud_menuMusicFadeDuratuion = 0.75f;
    JonesHud_bSystemIconsEnabled = true;
    JonesHud_hudState = 0;
    JonesHud_pMenuItemLinkedList = JonesHud_pCloseMenuItem = JonesHud_pCurSelectedMenuItem = NULL;
    JonesHud_pCurInvChangedItem = NULL;
    JonesHud_pHudCamera = NULL;
    JonesHud_pHudCanvas = NULL;
    JonesHud_pMenuItemTextFont = NULL;
    JonesHud_bMapOpen = 0;
    JonesHud_bRestoreActivated = JonesHud_bRestoreGameStatistics = JonesHud_bItemActivated = 0;
    JonesHud_bStartup = JonesHud_bOpen = true;
    JonesHud_bKeyStateUpdated = 0;
    JonesHud_curKeyId = -1;
    JonesHud_msecMenuItemMoveDuration = 250;
}

TEST_TEAR_DOWN(JonesHud)
{
    Sound_StopAllSounds();
    memset(JonesHud_apMenuItems, 0, sizeof(JonesHud_apMenuItems));
    JonesHud_pMenuItemLinkedList = JonesHud_pCloseMenuItem = JonesHud_pCurSelectedMenuItem = NULL;
    JonesHudTest_pPlayerThing = NULL;
    JonesHud_hSndChannelMusic = SOUND_INVALIDHANDLE;
    Sound_TestResetLipSyncState();
}

TEST(JonesHud, LongDialogCancelThenCloseReleasesThemeBeforeClockResume)
{
    JonesHudTest_OpenMenu();
    TEST_ASSERT_EQUAL_UINT(1, JonesHudTest_numCreates);
    TEST_ASSERT_EQUAL_FLOAT(0.44f, JonesHudTest_aBuffers[0].volume);
    // The real menu action receives the cancelled dialog result after a long
    // synthetic dwell. It must leave the inventory and its theme active.
    JonesHud_pCurSelectedMenuItem = &JonesHudTest_aItems[JONESHUD_MENU_LOAD_GAME];
    JonesHud_MenuActivateItem();
    TEST_ASSERT_TRUE(JonesHud_hudState & 0x01);
    TEST_ASSERT_FALSE(JonesHud_hudState & 0x04);
    TEST_ASSERT_EQUAL_UINT(1, JonesHudTest_numCreates);
    JonesHud_pCurSelectedMenuItem = NULL;
    JonesHud_msecTime = JonesHudTest_msecTime;
    JonesHud_MenuClose();
    JonesHudTest_FinishClose();
    TEST_ASSERT_EQUAL_UINT(1, JonesHudTest_numReleases);
    TEST_ASSERT_EQUAL_UINT(1, JonesHudTest_numResumes);
    TEST_ASSERT_EQUAL_UINT(1000, Sound_GetDeltaTime());
}

TEST(JonesHud, AcceptedLoadDialogClosesAndReleasesTheTheme)
{
    JonesHudTest_OpenMenu();
    JonesHudTest_dialogResult = 1;
    JonesHud_pCurSelectedMenuItem = &JonesHudTest_aItems[JONESHUD_MENU_LOAD_GAME];
    JonesHud_MenuActivateItem();
    TEST_ASSERT_TRUE(JonesHud_hudState & 0x04);
    TEST_ASSERT_TRUE(JonesHud_bRestoreActivated);
    TEST_ASSERT_EQUAL_STRING("test.nds", JonesHud_aSlectedNdsFilePath);
    JonesHudTest_FinishClose();
}

TEST(JonesHud, FailedLoadDialogLeavesTheMenuThemeOwnedUntilClose)
{
    JonesHudTest_OpenMenu();
    JonesHudTest_dialogResult = -1;
    JonesHud_pCurSelectedMenuItem = &JonesHudTest_aItems[JONESHUD_MENU_LOAD_GAME];
    JonesHud_MenuActivateItem();
    TEST_ASSERT_FALSE(JonesHud_hudState & 0x04);
    TEST_ASSERT_NOT_EQUAL(SOUND_INVALIDHANDLE, JonesHud_hSndChannelMusic);
    JonesHud_MenuClose();
    JonesHudTest_FinishClose();
}

TEST(JonesHud, FinishedThemeRepeatsOnlyWhileTheMenuIsOpen)
{
    JonesHudTest_OpenMenu();
    tSoundChannelHandle hFirst = JonesHud_hSndChannelMusic;
    Sound_StopChannel(hFirst); // production update releases a completed one-shot
    JonesHud_UpdateMenuMusic();
    TEST_ASSERT_NOT_EQUAL(hFirst, JonesHud_hSndChannelMusic);
    TEST_ASSERT_EQUAL_UINT(2, JonesHudTest_numCreates);
    JonesHud_MenuClose();
    JonesHudTest_FinishClose();
    TEST_ASSERT_EQUAL_UINT(2, JonesHudTest_numReleases);
}

TEST(JonesHud, RepeatedMenuSessionsNeverLeaveAnAudibleThemeInGameplay)
{
    for ( unsigned i = 0; i < 4; ++i )
    {
        JonesHudTest_OpenMenu();
        JonesHudTest_msecTime += i * 10000;
        JonesHud_MenuClose();
        JonesHudTest_FinishClose();
        TEST_ASSERT_EQUAL_UINT(i + 1, JonesHudTest_numCreates);
        TEST_ASSERT_EQUAL_UINT(i + 1, JonesHudTest_numReleases);
    }
}

TEST(JonesHud, ReopenDuringClosingDoesNotDuplicateTheTheme)
{
    JonesHudTest_OpenMenu();
    tSoundChannelHandle hFirst = JonesHud_hSndChannelMusic;
    JonesHud_MenuClose();
    // An open request during the close animation keeps the existing session;
    // it must neither duplicate the track nor lose the still-owned fade.
    JonesHud_MenuOpen();
    TEST_ASSERT_EQUAL_UINT(hFirst, JonesHud_hSndChannelMusic);
    TEST_ASSERT_NOT_NULL(Sound_GetChannel(hFirst));
    TEST_ASSERT_EQUAL_UINT(1, JonesHudTest_numCreates);
    TEST_ASSERT_EQUAL_UINT(0, JonesHudTest_numReleases);
    JonesHudTest_FinishClose();
}

TEST(JonesHud, FinishedFadeDoesNotRestartWhileMenuIsClosing)
{
    JonesHudTest_OpenMenu();
    JonesHud_MenuClose();
    JonesHudTest_msecTime += 751;
    Sound_UpdateFades();
    TEST_ASSERT_NULL(Sound_GetChannelBySoundHandle(1234u));
    JonesHud_UpdateMenuMusic();
    TEST_ASSERT_EQUAL_UINT(1, JonesHudTest_numCreates);
    JonesHudTest_FinishClose();
}

TEST(JonesHud, FailedPlaybackCanRetryAndStillClosesCleanly)
{
    JonesHudTest_failCreate = 1;
    JonesHudTest_OpenMenu();
    TEST_ASSERT_EQUAL_UINT(SOUND_INVALIDHANDLE, JonesHud_hSndChannelMusic);
    JonesHudTest_failCreate = 0;
    JonesHud_UpdateMenuMusic();
    TEST_ASSERT_NOT_EQUAL(SOUND_INVALIDHANDLE, JonesHud_hSndChannelMusic);
    JonesHud_MenuClose();
    JonesHudTest_FinishClose();
    TEST_ASSERT_EQUAL_UINT(1, JonesHudTest_numReleases);
}

TEST(JonesHud, DisabledOrMissingThemeDoesNotAllocateAudio)
{
    JonesHud_bMenuMusicEnabled = false;
    JonesHudTest_OpenMenu();
    JonesHud_MenuClose();
    JonesHudTest_FinishClose();
    JonesHud_bMenuMusicEnabled = true;
    JonesHud_aSoundFxHandles[0] = SOUND_INVALIDHANDLE;
    JonesHudTest_OpenMenu();
    JonesHud_MenuClose();
    JonesHudTest_FinishClose();
    TEST_ASSERT_EQUAL_UINT(0, JonesHudTest_numCreates);
}

TEST(JonesHud, HudCloseReleasesActiveAndClosingTheme)
{
    JonesHudTest_OpenMenu();
    JonesHud_MenuClose();
    // Menu entries here are static test storage, so leave them outside HUD's
    // heap-owned cleanup while exercising the real HUD close audio ownership.
    memset(JonesHud_apMenuItems, 0, sizeof(JonesHud_apMenuItems));
    JonesHud_Close();
    TEST_ASSERT_EQUAL_UINT(SOUND_INVALIDHANDLE, JonesHud_hSndChannelMusic);
    TEST_ASSERT_NULL(Sound_GetChannelBySoundHandle(1234u));
    TEST_ASSERT_EQUAL_UINT(1, JonesHudTest_numReleases);
}

TEST(JonesHud, ShutdownReleasesThemeAndClearsItsOwnership)
{
    JonesHudTest_OpenMenu();
    JonesHud_Shutdown();
    TEST_ASSERT_EQUAL_UINT(SOUND_INVALIDHANDLE, JonesHud_hSndChannelMusic);
    TEST_ASSERT_NULL(Sound_GetChannelBySoundHandle(1234u));
    TEST_ASSERT_EQUAL_UINT(1, JonesHudTest_numReleases);
}

// Added: Enhanced builds select the root column once it has slid in; the original needs one left or
// right press. A press that got there first wins.
TEST(JonesHud, OpeningMenuSelectsTheRootColumnOnceItHasSlidIn)
{
    JonesHudMenuItem root;
    memset(&root, 0, sizeof(root));
    root.id           = JONESHUD_MENU_IQ;
    root.nextUpItemId = -1;
    root.flags        = 0x01 | 0x80; // shown, still sliding in
    root.pos.x        = 0.5f;
    root.endMovePos.x = 1.0f;

    JonesHud_pMenuItemLinkedList  = &root;
    JonesHud_pCurSelectedMenuItem = NULL;
    JonesHud_bSelectRootOnOpen    = true;

    TEST_ASSERT_FALSE(JonesHud_SelectRootColumnOnOpen());
    TEST_ASSERT_NULL(JonesHud_pCurSelectedMenuItem);

    root.flags = 0x01;
    root.pos.x = 1.0f;
#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_TRUE(JonesHud_SelectRootColumnOnOpen());
    TEST_ASSERT_EQUAL_PTR(&root, JonesHud_pCurSelectedMenuItem);
    TEST_ASSERT_FALSE(JonesHud_bSelectRootOnOpen);
#else
    TEST_ASSERT_FALSE(JonesHud_SelectRootColumnOnOpen());
    TEST_ASSERT_NULL(JonesHud_pCurSelectedMenuItem);
#endif

    // Selected by a press before the slide ended: the pending selection is dropped.
    JonesHudMenuItem other;
    memset(&other, 0, sizeof(other));
    JonesHud_pCurSelectedMenuItem = &other;
    JonesHud_bSelectRootOnOpen    = true;
    TEST_ASSERT_FALSE(JonesHud_SelectRootColumnOnOpen());
    TEST_ASSERT_EQUAL_PTR(&other, JonesHud_pCurSelectedMenuItem);

    JonesHud_pCurSelectedMenuItem = NULL;
    JonesHud_pMenuItemLinkedList  = NULL;
    JonesHud_bSelectRootOnOpen    = false;
}

// Added: the shared hand-in-hand rule covers every hand-held menu item and is locked off in QOL-off
// builds.
TEST(JonesHud, MenuItemInHandRuleCoversHandHeldItems)
{
    JonesHudTest_playerThing.type = SITH_THING_PLAYER;
    JonesHudTest_playerThing.thingInfo.actorInfo.pPlayer = &JonesHudTest_player;

    static const int aMenuIds[] = {
        JONESHUD_MENU_INVITEM_ZIPPO,
        JONESHUD_MENU_INVITEM_WEAP_MIRROR,
        JONESHUD_MENU_INVITEM_IMP1,
        JONESHUD_MENU_INVITEM_IMP2,
        JONESHUD_MENU_INVITEM_IMP3,
        JONESHUD_MENU_INVITEM_IMP4,
        JONESHUD_MENU_INVITEM_IMP5,
    };
    static const int aInventoryIds[] = {
        SITHWEAPON_ZIPPO,
        SITHWEAPON_MIRROR,
        SITHWEAPON_IMP1,
        SITHWEAPON_IMP2,
        SITHWEAPON_IMP3,
        SITHWEAPON_IMP4,
        SITHWEAPON_IMP5,
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        JonesHudTest_player.curWeaponID = aInventoryIds[i];
#ifdef J3D_QOL_IMPROVEMENTS
        TEST_ASSERT_TRUE(JonesHud_IsWeaponMenuItem(aMenuIds[i]));
        TEST_ASSERT_TRUE(JonesHud_IsMenuItemInHand(&JonesHudTest_playerThing,
            aMenuIds[i], aInventoryIds[i]));
        TEST_ASSERT_FALSE(JonesHud_IsMenuItemInHand(&JonesHudTest_playerThing,
            JONESHUD_MENU_INVITEM_CHALK, aInventoryIds[i]));
        TEST_ASSERT_FALSE(JonesHud_IsMenuItemInHand(&JonesHudTest_playerThing,
            JONESHUD_MENU_INVITEM_ZIPPO, SITHWEAPON_PISTOL));
#else
        TEST_ASSERT_FALSE(JonesHud_IsMenuItemInHand(&JonesHudTest_playerThing,
            aMenuIds[i], aInventoryIds[i]));
#endif
    }

    JonesHudTest_player.curWeaponID = SITHWEAPON_NO_WEAPON;
    TEST_ASSERT_FALSE(JonesHud_IsMenuItemInHand(&JonesHudTest_playerThing,
        JONESHUD_MENU_INVITEM_ZIPPO, SITHWEAPON_NO_WEAPON));
    TEST_ASSERT_FALSE(JonesHud_IsMenuItemInHand(NULL, JONESHUD_MENU_INVITEM_ZIPPO,
        SITHWEAPON_ZIPPO));
    TEST_ASSERT_FALSE(JonesHud_IsWeaponMenuItem(JONESHUD_MENU_INVITEM_CHALK));
}

// Added: choosing a hand-held item Indy already holds puts it away for every hand-held menu item
// in Enhanced builds; an item in hand that is not chosen, or nothing in hand, still selects it.
TEST(JonesHud, ChoosingAHandHeldItemInHandPutsItAway)
{
    JonesHudTest_playerThing.type = SITH_THING_PLAYER;
    JonesHudTest_playerThing.thingInfo.actorInfo.pPlayer = &JonesHudTest_player;

    static const int aMenuIds[] = {
        JONESHUD_MENU_INVITEM_ZIPPO,
        JONESHUD_MENU_INVITEM_WEAP_MIRROR,
        JONESHUD_MENU_INVITEM_IMP1,
        JONESHUD_MENU_INVITEM_IMP2,
        JONESHUD_MENU_INVITEM_IMP3,
        JONESHUD_MENU_INVITEM_IMP4,
        JONESHUD_MENU_INVITEM_IMP5,
    };
    static const int aInventoryIds[] = {
        SITHWEAPON_ZIPPO,
        SITHWEAPON_MIRROR,
        SITHWEAPON_IMP1,
        SITHWEAPON_IMP2,
        SITHWEAPON_IMP3,
        SITHWEAPON_IMP4,
        SITHWEAPON_IMP5,
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        JonesHudTest_player.curWeaponID = aInventoryIds[i];
        JonesHudTest_numCalls           = 0;
        JonesHudTest_numDeselectCalls   = 0;
        JonesHudTest_selectedWeaponId   = -1;
        JonesHud_UseInventoryItem(aMenuIds[i], aInventoryIds[i]);
#ifdef J3D_QOL_IMPROVEMENTS
        TEST_ASSERT_EQUAL_INT(1, JonesHudTest_numDeselectCalls);
        TEST_ASSERT_EQUAL_INT(-1, JonesHudTest_selectedWeaponId);
#else
        TEST_ASSERT_EQUAL_INT(0, JonesHudTest_numDeselectCalls);
        TEST_ASSERT_EQUAL_INT(aInventoryIds[i], JonesHudTest_selectedWeaponId);
#endif
    }

    // Another item in hand selects the chosen one instead of putting it away.
    JonesHudTest_player.curWeaponID = SITHWEAPON_PISTOL;
    JonesHudTest_numCalls           = 0;
    JonesHudTest_numDeselectCalls   = 0;
    JonesHudTest_selectedWeaponId   = -1;
    JonesHud_UseInventoryItem(JONESHUD_MENU_INVITEM_ZIPPO, SITHWEAPON_ZIPPO);
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_numDeselectCalls);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_ZIPPO, JonesHudTest_selectedWeaponId);

    // Nothing in hand selects the chosen item too.
    JonesHudTest_player.curWeaponID = SITHWEAPON_NO_WEAPON;
    JonesHudTest_numCalls           = 0;
    JonesHudTest_numDeselectCalls   = 0;
    JonesHudTest_selectedWeaponId   = -1;
    JonesHud_UseInventoryItem(JONESHUD_MENU_INVITEM_WEAP_MIRROR, SITHWEAPON_MIRROR);
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_numDeselectCalls);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MIRROR, JonesHudTest_selectedWeaponId);

    // While a weapon mounts the wait stays first, also for the lighter.
    JonesHudTest_player.curWeaponID = SITHWEAPON_ZIPPO;
    JonesHudTest_bWeaponMounting    = 1;
    JonesHudTest_numCalls           = 0;
    JonesHudTest_numDeselectCalls   = 0;
    JonesHudTest_selectedWeaponId   = -1;
    JonesHud_selectedWeaponID       = -1;
    JonesHud_UseInventoryItem(JONESHUD_MENU_INVITEM_ZIPPO, SITHWEAPON_ZIPPO);
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_numDeselectCalls);
    TEST_ASSERT_EQUAL_INT(-1, JonesHudTest_selectedWeaponId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_ZIPPO, JonesHud_selectedWeaponID);
    JonesHudTest_bWeaponMounting = 0;
    JonesHud_selectedWeaponID    = -1;
}

// Fixed: with the Enhanced 50 Hz fixed tick the HUD runs inside the BeginDraw/EndDraw bracket of
// JonesMain_ProcessGame. Activating an inventory item changes the simulation (deploying the raft
// boards the raft player thing), and the frame's EndDraw restored the stale pre-draw snapshot over
// it: the DISABLED|REMOTE flags came back, the puppet was reset and Indy stayed in the boarding
// animation forever (Tian Shan, 02_riv). The drawn pose must end before the activation, and because
// the menu pauses the game - no tick re-captures the snapshots - they must be re-captured after it.
TEST(JonesHud, ActivatingAnInventoryItemEndsTheDrawPoseFirst)
{
    JonesHudMenuItem item;
    memset(&item, 0, sizeof(item));
    item.id          = JONESHUD_MENU_INVITEM_LIMP_RAFT;
    item.inventoryID = 42; // any in-range id; the test type is unregistered, so it cannot be disabled

    JonesHudTest_OpenMenu();
    JonesHudTest_playerThing.type = SITH_THING_PLAYER; // sithInventory_SetCurrentItem asserts it
    JonesHudTest_bAllowActivate   = 1;
    JonesHudTest_activateResult   = 1;
    JonesHud_pCurSelectedMenuItem = &item;
    JonesHud_MenuActivateItem();

    TEST_ASSERT_EQUAL_size_t(3, JonesHudTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_EndDraw, JonesHudTest_aCallLog[0]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_ActivateItem, JonesHudTest_aCallLog[1]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_SyncToSimulation, JonesHudTest_aCallLog[2]);
}

// Fixed: the menu weapon select changes the simulation the same way; end the drawn pose before it
// and re-capture the snapshots after it.
TEST(JonesHud, ChoosingAWeaponFromTheMenuEndsTheDrawPoseFirst)
{
    JonesHudMenuItem item;
    memset(&item, 0, sizeof(item));
    item.id          = JONESHUD_MENU_WEAP_PISTOL;
    item.inventoryID = SITHWEAPON_PISTOL;

    JonesHudTest_OpenMenu();
    JonesHudTest_playerThing.type = SITH_THING_PLAYER;
    JonesHud_pCurSelectedMenuItem = &item;
    JonesHud_MenuActivateItem();

    TEST_ASSERT_EQUAL_size_t(3, JonesHudTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_EndDraw, JonesHudTest_aCallLog[0]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_SelectWeapon, JonesHudTest_aCallLog[1]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_SyncToSimulation, JonesHudTest_aCallLog[2]);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, JonesHudTest_selectedWeaponId);
    TEST_ASSERT_EQUAL_INT(-1, JonesHud_selectedWeaponID);
}

// Fixed: Save and quit runs inside the fixed-tick draw bracket; the save must store the simulation
// state, so the drawn pose ends before the save is written. Processing the save re-captures the
// fixed-tick snapshots through JonesGamesaveStep, which also ends the drawn pose (a no-op here).
TEST(JonesHud, SaveAndQuitEndsTheDrawPoseBeforeSaving)
{
    JonesHudTest_exitDialogResult = 1187;

    TEST_ASSERT_EQUAL_INT(1, JonesHud_ShowExitGame());

    TEST_ASSERT_EQUAL_size_t(5, JonesHudTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_EndDraw, JonesHudTest_aCallLog[0]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_GamesaveSave, JonesHudTest_aCallLog[1]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_EndDraw, JonesHudTest_aCallLog[2]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_GamesaveProcess, JonesHudTest_aCallLog[3]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_SyncToSimulation, JonesHudTest_aCallLog[4]);
    TEST_ASSERT_EQUAL_INT(1, JonesHud_bExitActivated);
}

// Quitting without saving writes nothing and leaves the drawn pose alone.
TEST(JonesHud, QuitWithoutSavingDoesNotTouchTheDrawPose)
{
    JonesHudTest_exitDialogResult = 1;

    TEST_ASSERT_EQUAL_INT(1, JonesHud_ShowExitGame());

    TEST_ASSERT_EQUAL_size_t(0, JonesHudTest_numCalls);
    TEST_ASSERT_EQUAL_INT(1, JonesHud_bExitActivated);
}

TEST(JonesHud, MenuCloseKeepsEveryCollapsedColumnBit)
{
    JonesHudMenuItem a, b, upA, upB;
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    memset(&upA, 0, sizeof(upA));
    memset(&upB, 0, sizeof(upB));

    upA.id = JONESHUD_MENU_HELP;
    upA.flags = 0x01;
    upB.id = JONESHUD_MENU_HELP;
    upB.flags = 0x01;
    JonesHud_apMenuItems[0] = &upA;
    JonesHud_apMenuItems[1] = &upB;

    a.id = JONESHUD_MENU_IQ;
    a.nextUpItemId = 0;
    a.nextRightItemId = 2;
    a.flags = 0x02;
    a.pos.z = 1.0f;

    b.id = JONESHUD_MENU_HELP;
    b.nextUpItemId = 1;
    b.nextRightItemId = -1;
    b.flags = 0x02 | 0x01;
    b.pos.z = 1.0f;
    JonesHud_apMenuItems[2] = &b;

    JonesHud_pMenuItemLinkedList = &a;
    JonesHud_rootMenuItemId = a.id;
    JonesHud_selectedWeaponMenuItemID = -1;
    JonesHud_selectedItemsMenuItemID = -1;
    JonesHud_selectedSystemMenuItemID = -1;
    JonesHud_selectedTreasuresMenuItemID = -1;
    JonesHud_invMenuMaxZ = 0.0f;
    JonesHud_item_flag_state_55514C = 0;
    JonesHud_hSndChannelMusic = SOUND_INVALIDHANDLE;

    JonesHud_MenuClose();

    // Fixed: the original cleared all eight bits on every iteration, so only the last column survived.
    TEST_ASSERT_EQUAL_HEX32(0x03, JonesHud_item_flag_state_55514C & 0xFF);
}

// The Modern and pad schemes bind Activate to the right trigger, a scheme axis id (0x8005) outside
// the key range. The inventory reads every Activate binding through JonesHud_GetKey, which used to
// pass it to stdControl_ReadKey and hit its key-range assert when the inventory opened.
TEST(JonesHud, GetKeyIgnoresIdsOutsideTheKeyRange)
{
    JonesHud_bKeyStateUpdated = 0;
    JonesHud_curKeyId = STDKEY_RETURN;
    JonesHud_msecMenuItemMoveCurDuration = 200;
    JonesHud_msecLastKeyPressTime = 1000;
    JonesHud_msecTime = 1050;

    TEST_ASSERT_EQUAL_INT(0, JonesHud_GetKey(STDCONTROL_MAX_KEYID));
    TEST_ASSERT_EQUAL_INT(0, JonesHud_GetKey(0x8005u));
    TEST_ASSERT_EQUAL_INT(STDKEY_RETURN, JonesHud_curKeyId);
    TEST_ASSERT_EQUAL_UINT(200, JonesHud_msecMenuItemMoveCurDuration);
}

static int JonesHudTest_GetFreshKey(unsigned int keyId)
{
    JonesHud_bKeyStateUpdated = 0;
    return JonesHud_GetKey(keyId);
}

// Added: the Modern scheme binds no gamepad control to walk and turn, so the inventory reads the
// D-pad and the left stick itself in the Modern style.
TEST(JonesHud, GetKeyReadsTheDpadAndLeftStickInTheModernStyle)
{
    JonesHudTest_bModernStyle = 1;

    JonesHudTest_pressedKeyId = STDCONTROL_JOYSTICK_GETPOVUP(0, 0);
    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_GetFreshKey(STDKEY_UP));
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_GetFreshKey(STDKEY_DOWN));
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_GetFreshKey(STDKEY_LEFT));
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_GetFreshKey(STDKEY_RIGHT));

    JonesHudTest_pressedKeyId = STDCONTROL_JOYSTICK_GETPOVRIGHT(0, 0);
    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_GetFreshKey(STDKEY_RIGHT));
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_GetFreshKey(STDKEY_UP));

    JonesHudTest_pressedKeyId = STDKEY_ESCAPE; // no direction key held
    JonesHudTest_rawAxisId    = STDCONTROL_GET_JOYSTICK_AXIS(0, STDCONTROL_JOYSTICK_AXIS_X);
    JonesHudTest_rawAxisValue = -30000;
    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_GetFreshKey(STDKEY_LEFT));
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_GetFreshKey(STDKEY_RIGHT));

    // A small push inside the menu threshold is not a direction.
    JonesHudTest_rawAxisValue = -8000;
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_GetFreshKey(STDKEY_LEFT));

    JonesHudTest_rawAxisId    = STDCONTROL_GET_JOYSTICK_AXIS(0, STDCONTROL_JOYSTICK_AXIS_Y);
    JonesHudTest_rawAxisValue = 30000;
    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_GetFreshKey(STDKEY_DOWN));
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_GetFreshKey(STDKEY_UP));

    JonesHudTest_bModernStyle = 0;
    JonesHudTest_pressedKeyId = JONESHUDTEST_ANY_CONTROL;
    JonesHudTest_rawAxisId    = (size_t)-1;
}

// Added: the Modern style selects with A (button 0); Classic keeps only the Activate bindings.
TEST(JonesHud, ModernMenuSelectReadsTheAButton)
{
    JonesHudTest_pressedKeyId = STDCONTROL_JOYSTICK_GETBUTTON(0, 0);

    JonesHudTest_bModernStyle = 1;
    JonesHud_bKeyStateUpdated = 0;
    TEST_ASSERT_EQUAL_INT(1, JonesHud_GetModernMenuSelectKey());

    JonesHudTest_bModernStyle = 0;
    JonesHud_bKeyStateUpdated = 0;
    TEST_ASSERT_EQUAL_INT(0, JonesHud_GetModernMenuSelectKey());

    JonesHudTest_pressedKeyId = STDCONTROL_JOYSTICK_GETBUTTON(0, 1);
    JonesHudTest_bModernStyle = 1;
    JonesHud_bKeyStateUpdated = 0;
    TEST_ASSERT_EQUAL_INT(0, JonesHud_GetModernMenuSelectKey());

    JonesHudTest_bModernStyle = 0;
    JonesHudTest_pressedKeyId = JONESHUDTEST_ANY_CONTROL;
}

// The Classic style keeps the original reading: only the controls bound to walk and turn.
TEST(JonesHud, GetKeyIgnoresTheDpadAndLeftStickInTheClassicStyle)
{
    JonesHudTest_bModernStyle  = 0;
    JonesHudTest_pressedKeyId  = STDCONTROL_JOYSTICK_GETPOVUP(0, 0);
    JonesHudTest_rawAxisId     = STDCONTROL_GET_JOYSTICK_AXIS(0, STDCONTROL_JOYSTICK_AXIS_Y);
    JonesHudTest_rawAxisValue  = -30000;

    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_GetFreshKey(STDKEY_UP));

    JonesHudTest_pressedKeyId  = JONESHUDTEST_ANY_CONTROL;
    JonesHudTest_rawAxisId     = (size_t)-1;
}

TEST(JonesHud, GetKeyKeepsAcceleratingForTheHeldKey)
{
    JonesHud_bKeyStateUpdated = 0;
    JonesHud_curKeyId = STDKEY_RETURN;
    JonesHud_msecMenuItemMoveCurDuration = 200;
    JonesHud_msecLastKeyPressTime = 1000;
    JonesHud_msecTime = 1050;

    TEST_ASSERT_EQUAL_INT(1, JonesHud_GetKey(STDKEY_RETURN));

    // Fixed: the original reset the repeat delay to the full duration on every poll.
    TEST_ASSERT_EQUAL_UINT(150, JonesHud_msecMenuItemMoveCurDuration);
    TEST_ASSERT_EQUAL_INT(STDKEY_RETURN, JonesHud_curKeyId);
}

// Added: the indicators anchor to the screen edges inside a centered 16:9 safe area on wider
// canvases. These hand-worked positions keep the 4:3 and 16:9 layout and move the indicators in
// from the corners at 21:9.
static void JonesHudTest_SetLayoutInputs(uint32_t width, uint32_t height)
{
    JonesHud_widthAspectRatioScale  = (float)width / RD_REF_WIDTH;
    JonesHud_heightAspectRatioScale = (float)height / RD_REF_HEIGHT;
    JonesHud_healthIndPosX          = 0.041379310f;
    JonesHud_healthIndPosY          = 0.942857142f;
    JonesHud_healthIndSize          = 60.0f;
    JonesHud_enduranceIndPosX       = 0.102f;
    JonesHud_enduranceIndPosY       = 0.95f;
    JonesHud_enduranceIndSize       = 60.0f;
}

TEST(JonesHud, UpdateHudLayoutKeepsEdgeAnchorsAtFourByThree)
{
    JonesHudTest_SetLayoutInputs(1024, 768);
    JonesHud_UpdateHUDLayout(1024, 768);

    TEST_ASSERT_EQUAL_FLOAT(38.4f, JonesHud_healthIndRect.x);
    TEST_ASSERT_EQUAL_FLOAT(96.0f, JonesHud_healthIndRect.width);
    TEST_ASSERT_EQUAL_FLOAT(94.656f, JonesHud_enduranceRect.x);
}

TEST(JonesHud, UpdateHudLayoutKeepsEdgeAnchorsAtSixteenByNine)
{
    JonesHudTest_SetLayoutInputs(1280, 720);
    JonesHud_UpdateHUDLayout(1280, 720);

    TEST_ASSERT_EQUAL_FLOAT(36.0f, JonesHud_healthIndRect.x);
    TEST_ASSERT_EQUAL_FLOAT(90.0f, JonesHud_healthIndRect.width);
    TEST_ASSERT_EQUAL_FLOAT(88.74f, JonesHud_enduranceRect.x);
}

TEST(JonesHud, UpdateHudLayoutAnchorsInsideSafeAreaAtTwentyOneByNine)
{
    JonesHudTest_SetLayoutInputs(1680, 720);
    JonesHud_UpdateHUDLayout(1680, 720);

    // The 16:9 safe area is 1280 wide, centered: its left edge is at 200.
    TEST_ASSERT_EQUAL_FLOAT(236.0f, JonesHud_healthIndRect.x);
    TEST_ASSERT_EQUAL_FLOAT(288.74f, JonesHud_enduranceRect.x);
}

// Added: the jeep and minecar boarding prompt maps to its Drive label.
TEST(JonesHud, InteractionPromptMapsDrive)
{
    TEST_ASSERT_EQUAL_INT(JONESHUD_INTERACTIONPROMPT_DRIVE,
        JonesHud_InteractionPromptFromKind(SITHPLAYERINTERACTION_DRIVE));
    TEST_ASSERT_EQUAL_STRING("Drive",
        JonesHud_InteractionPromptVerb(JONESHUD_INTERACTIONPROMPT_DRIVE));
    TEST_ASSERT_EQUAL_STRING("Use",
        JonesHud_InteractionPromptVerb(JONESHUD_INTERACTIONPROMPT_USE));
}

// Added: the shared HUD suppression query covers the interaction prompt's menu, game-over and
// item-change states.
TEST(JonesHud, OverlayIsSuppressedByMenuGameOverAndItemChange)
{
    JonesHudTest_bMenuVisible     = 0;
    JonesHud_hudState             = 0;
    JonesHud_pCurInvChangedItem   = NULL;
    TEST_ASSERT_FALSE(JonesHud_IsOverlaySuppressed());

    JonesHud_hudState = 0x01;
    TEST_ASSERT_TRUE(JonesHud_IsOverlaySuppressed());
    JonesHud_hudState = 0x10;
    TEST_ASSERT_TRUE(JonesHud_IsOverlaySuppressed());
    JonesHud_hudState = 0;

    JonesHudTest_bMenuVisible = 1;
    TEST_ASSERT_TRUE(JonesHud_IsOverlaySuppressed());
    JonesHudTest_bMenuVisible = 0;

    JonesHudMenuItem item;
    memset(&item, 0, sizeof(item));
    JonesHud_pCurInvChangedItem = &item;
    TEST_ASSERT_TRUE(JonesHud_IsOverlaySuppressed());
    // Added: the new query drops only the item-change part.
    TEST_ASSERT_FALSE(JonesHud_IsOverlaySuppressedByMenu());
    JonesHud_pCurInvChangedItem = NULL;
    TEST_ASSERT_FALSE(JonesHud_IsOverlaySuppressed());

    JonesHud_hudState = 0x01;
    TEST_ASSERT_TRUE(JonesHud_IsOverlaySuppressedByMenu());
    JonesHud_hudState = 0x10;
    TEST_ASSERT_TRUE(JonesHud_IsOverlaySuppressedByMenu());
    JonesHud_hudState = 0;
    JonesHudTest_bMenuVisible = 1;
    TEST_ASSERT_TRUE(JonesHud_IsOverlaySuppressedByMenu());
    JonesHudTest_bMenuVisible = 0;
    TEST_ASSERT_FALSE(JonesHud_IsOverlaySuppressedByMenu());
}

// Added: the open steps run in the original's order and the row takes the same path up to and
// including the pause, music and inv_expand.wav. The original inventory is untouched otherwise.
TEST(JonesHud, OpenOrderMatchesTheOriginalAndRowLeavesTheOriginalUntouched)
{
    JonesHudTest_bAllowPauseGame = 1;
    JonesHudTest_bAllowReticlePause = 1;
    static const size_t aExpected[] = {
        JonesHudTest_Order_Thumbnail,
        JonesHudTest_Order_MapToggle,
        JonesHudTest_Order_ResetMouse,
        JonesHudTest_Order_Pause,
        JonesHudTest_Order_ReticlePause,
    };

    JonesHud_bMenuEnabled = 1;
    JonesHudTest_bMapVisible = 1;
    JonesHudTest_bMenuVisible = 0;

    // Original inventory path.
    JonesHud_ToggleMenuFromDevice(false);
    JonesHud_OpenInventoryMenu();
    TEST_ASSERT_EQUAL_size_t(STD_ARRAYLEN(aExpected), JonesHudTest_numOrderCalls);
    for ( size_t i = 0; i < STD_ARRAYLEN(aExpected); ++i )
    {
        TEST_ASSERT_EQUAL_size_t(aExpected[i], JonesHudTest_aOrderLog[i]);
    }
    TEST_ASSERT_TRUE(JonesHud_hudState & 0x01);
    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_numRowOpen);
    TEST_ASSERT_FALSE(JonesHudTest_bRowActive);
    TEST_ASSERT_NOT_NULL(JonesHud_pMenuItemLinkedList);
    TEST_ASSERT_TRUE(JonesHudTest_bMenuVisible);

    // Close the original menu and prepare the row path.
    JonesHudTest_msecTime += 101;
    JonesHud_msecTime = JonesHudTest_msecTime;
    JonesHud_UpdateItem(JonesHud_pMenuItemLinkedList);
    JonesHud_MenuClose();
    JonesHudTest_FinishClose();
    TEST_ASSERT_EQUAL_INT(0, JonesHud_hudState);
    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_bMapVisible);

    JonesHudTest_numOrderCalls = 0;
    JonesHudTest_bNewInventoryEnabled = 1;
    JonesHudTest_bWeaponWheelEnabled  = 1;
    JonesHudTest_bFixedTickEnabled    = 1;
    JonesHudTest_bModernStyle         = 1;
    JonesHudTest_bMenuVisible         = 0;

    JonesHud_ToggleMenuFromDevice(true);
    JonesHud_OpenInventoryMenu();

    TEST_ASSERT_EQUAL_size_t(STD_ARRAYLEN(aExpected), JonesHudTest_numOrderCalls);
    for ( size_t i = 0; i < STD_ARRAYLEN(aExpected); ++i )
    {
        TEST_ASSERT_EQUAL_size_t(aExpected[i], JonesHudTest_aOrderLog[i]);
    }
    TEST_ASSERT_TRUE(JonesHud_hudState & 0x01);
    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_numRowOpen);
    TEST_ASSERT_TRUE(JonesHudTest_bRowActive);
    TEST_ASSERT_TRUE(JonesHud_bRowInventory);
    TEST_ASSERT_NULL(JonesHud_pMenuItemLinkedList); // original menu not built
    TEST_ASSERT_TRUE(JonesHudTest_bMenuVisible);
    TEST_ASSERT_TRUE(JonesHud_IsOverlaySuppressed());
    TEST_ASSERT_TRUE(JonesHud_IsOverlaySuppressedByMenu());
    TEST_ASSERT_EQUAL_UINT(2, JonesHudTest_numCreates); // music once per open, no inv_expand handle

    JonesHud_FinishInventoryClose();
}

// Added: the close end runs the same steps in the same order for the original menu's close
// animation and the new row's fade.
TEST(JonesHud, CloseOrderMatchesTheOriginal)
{
    JonesHudTest_bAllowPauseGame = 1;
    JonesHudTest_bAllowReticlePause = 1;
    static const size_t aExpected[] = {
        JonesHudTest_Order_CloseRestore,
        JonesHudTest_Order_Resume,
        JonesHudTest_Order_ReticleResume,
        JonesHudTest_Order_MapToggle,
    };

    JonesHud_bMenuEnabled = 1;
    JonesHudTest_bMapVisible = 1;
    JonesHudTest_bMenuVisible = 0;
    JonesHud_ToggleMenuFromDevice(false);
    JonesHud_OpenInventoryMenu();
    JonesHudTest_msecTime += 101;
    JonesHud_msecTime = JonesHudTest_msecTime;
    JonesHud_UpdateItem(JonesHud_pMenuItemLinkedList);

    JonesHudTest_numOrderCalls = 0;
    JonesHud_MenuClose();
    JonesHudTest_msecTime += 1000;
    JonesHud_msecTime = JonesHudTest_msecTime;
    JonesHud_UpdateItem(JonesHud_pMenuItemLinkedList);
    TEST_ASSERT_EQUAL_size_t(STD_ARRAYLEN(aExpected), JonesHudTest_numOrderCalls);
    for ( size_t i = 0; i < STD_ARRAYLEN(aExpected); ++i )
    {
        TEST_ASSERT_EQUAL_size_t(aExpected[i], JonesHudTest_aOrderLog[i]);
    }
    TEST_ASSERT_EQUAL_INT(0, JonesHud_hudState);

    // The row's finish is the same shared function with the same order.
    JonesHudTest_numOrderCalls = 0;
    JonesHud_hudState = 0x01;
    JonesHudTest_bMenuVisible = 1;
    JonesHud_bMapOpen = 1;
    JonesHudTest_bMapVisible = 0;
    JonesHud_FinishInventoryClose();
    TEST_ASSERT_EQUAL_size_t(STD_ARRAYLEN(aExpected), JonesHudTest_numOrderCalls);
    for ( size_t i = 0; i < STD_ARRAYLEN(aExpected); ++i )
    {
        TEST_ASSERT_EQUAL_size_t(aExpected[i], JonesHudTest_aOrderLog[i]);
    }
}

// Added: the inventory key requests a row close without clearing the opened state during the
// fade, so Escape cannot open the pause menu in the same press and the wheel/save stay blocked.
TEST(JonesHud, InventoryKeyRequestsARowCloseAndKeepsTheMenuStateDuringTheFade)
{
    JonesHudTest_bAllowPauseGame = 1;
    JonesHudTest_bAllowReticlePause = 1;
    JonesHud_bMenuEnabled = 1;
    JonesHudTest_bNewInventoryEnabled = 1;
    JonesHudTest_bWeaponWheelEnabled  = 1;
    JonesHudTest_bFixedTickEnabled    = 1;
    JonesHudTest_bModernStyle         = 1;
    JonesHudTest_bMenuVisible         = 0;
    JonesHud_ToggleMenuFromDevice(false);
    JonesHud_OpenInventoryMenu();
    TEST_ASSERT_TRUE(JonesHudTest_bRowActive);
    TEST_ASSERT_TRUE(JonesHudTest_bMenuVisible);

    JonesHud_ToggleMenuFromDevice(false);
    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_numRowCloseRequests);
    TEST_ASSERT_TRUE(JonesHudTest_bMenuVisible);
    TEST_ASSERT_TRUE(JonesHud_hudState & 0x01);
    TEST_ASSERT_TRUE(JonesHud_IsOverlaySuppressedByMenu());

    JonesHud_FinishInventoryClose();
}

// Added: using an inventory item through the shared function keeps the same fixed-tick draw
// guard order for normal items, refusals and weapons.
TEST(JonesHud, SharedUseNormalItemEndsTheDrawPoseAndSyncs)
{
    JonesHudTest_playerThing.type = SITH_THING_PLAYER;
    JonesHudTest_bAllowActivate   = 1;
    JonesHudTest_activateResult   = 1;

    JonesHud_UseInventoryItem(JONESHUD_MENU_INVITEM_CHALK, 42);

    TEST_ASSERT_EQUAL_size_t(3, JonesHudTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_EndDraw, JonesHudTest_aCallLog[0]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_ActivateItem, JonesHudTest_aCallLog[1]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_SyncToSimulation, JonesHudTest_aCallLog[2]);
}

TEST(JonesHud, SharedUseRefusedItemPlaysIndysVoiceAndStillSyncs)
{
    static SithSector sector;
    memset(&sector, 0, sizeof(sector));
    JonesHudTest_playerThing.type      = SITH_THING_PLAYER;
    JonesHudTest_playerThing.pInSector = &sector;
    JonesHudTest_bAllowActivate        = 1;
    JonesHudTest_activateResult        = 0;
    JonesHud_aSoundFxHandles[7]        = 1234u;
    JonesHud_curWhoopsSndFxIdx         = -1;

    JonesHud_UseInventoryItem(JONESHUD_MENU_INVITEM_CHALK, 42);

    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_numVoiceCalls);
    TEST_ASSERT_EQUAL_size_t(3, JonesHudTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_EndDraw, JonesHudTest_aCallLog[0]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_ActivateItem, JonesHudTest_aCallLog[1]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_SyncToSimulation, JonesHudTest_aCallLog[2]);
}

TEST(JonesHud, SharedUseWeaponTypeSelectsAndWaitsWhileMounting)
{
    JonesHudTest_playerThing.type = SITH_THING_PLAYER;
    JonesHudTest_bWeaponMounting  = 1;

    JonesHud_UseInventoryItem(JONESHUD_MENU_WEAP_PISTOL, SITHWEAPON_PISTOL);

    // While a weapon mounts only the pending selection is kept, and the pose still ends and syncs.
    TEST_ASSERT_EQUAL_size_t(2, JonesHudTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_EndDraw, JonesHudTest_aCallLog[0]);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_SyncToSimulation, JonesHudTest_aCallLog[1]);
    TEST_ASSERT_EQUAL_INT(-1, JonesHudTest_selectedWeaponId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, JonesHud_selectedWeaponID);

    JonesHudTest_numCalls = 0;
    JonesHudTest_bWeaponMounting = 0;
    JonesHudTest_selectedWeaponId = -1;
    JonesHud_UseInventoryItem(JONESHUD_MENU_WEAP_PISTOL, SITHWEAPON_PISTOL);
    TEST_ASSERT_EQUAL_size_t(3, JonesHudTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(JonesHudTest_Call_SelectWeapon, JonesHudTest_aCallLog[1]);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, JonesHudTest_selectedWeaponId);
    TEST_ASSERT_EQUAL_INT(-1, JonesHud_selectedWeaponID);
}

TEST(JonesHud, BlockedItemPlaysTheShortMenuSound)
{
    JonesHud_aSoundFxHandles[2] = 1234u;
    JonesHud_hCurSndChannel = SOUND_INVALIDHANDLE;

    JonesHud_PlayBlockedItemSound();

    TEST_ASSERT_NOT_EQUAL(SOUND_INVALIDHANDLE, JonesHud_hCurSndChannel);
    TEST_ASSERT_EQUAL_UINT(1, JonesHudTest_numCreates);
}

// Added: when the decision is off the original inventory opens exactly as before and no row
// state is touched.
TEST(JonesHud, OriginalInventoryRunsWhenTheRowDoesNotApply)
{
    // The original inventory must leave the engine's pause fade alone.
    sithRender_SetPauseFadeEnabled(false);
    JonesHudTest_bAllowPauseGame = 1;
    JonesHudTest_bAllowReticlePause = 1;
    JonesHud_bMenuEnabled = 1;
    JonesHudTest_bNewInventoryEnabled = 1;
    JonesHudTest_bWeaponWheelEnabled  = 0; // missing condition: original path
    JonesHudTest_bFixedTickEnabled    = 1;
    JonesHudTest_bModernStyle         = 1;
    JonesHudTest_bMenuVisible         = 0;

    JonesHud_ToggleMenuFromDevice(false);
    JonesHud_OpenInventoryMenu();

    TEST_ASSERT_EQUAL_INT(0, JonesHudTest_numRowOpen);
    TEST_ASSERT_FALSE(sithRender_IsPauseFadeEnabled());
    TEST_ASSERT_FALSE(JonesHudTest_bRowActive);
    TEST_ASSERT_FALSE(JonesHud_bRowInventory);
    TEST_ASSERT_NOT_NULL(JonesHud_pMenuItemLinkedList);
    TEST_ASSERT_TRUE(JonesHud_hudState & 0x01);

    JonesHudTest_msecTime += 101;
    JonesHud_msecTime = JonesHudTest_msecTime;
    JonesHud_UpdateItem(JonesHud_pMenuItemLinkedList);
    JonesHud_MenuClose();
    JonesHudTest_FinishClose();
    sithRender_SetPauseFadeEnabled(true);
}

// Added: a level reset (new level or load) while the row is open drops the row session and the
// opened state; a death with the row open still reaches the game-over path.
TEST(JonesHud, LevelEndResetsAnOpenRowAndDyingPlayerReachesGameOver)
{
    JonesHudTest_bAllowPauseGame = 1;
    JonesHudTest_bAllowReticlePause = 1;
    JonesHudTest_bAllowReticleUpdate = 1;
    JonesHudTest_bAllowResetStatisticsGameTime = 1;
    JonesHud_bMenuEnabled = 1;
    JonesHudTest_bNewInventoryEnabled = 1;
    JonesHudTest_bWeaponWheelEnabled  = 1;
    JonesHudTest_bFixedTickEnabled    = 1;
    JonesHudTest_bModernStyle         = 1;
    JonesHudTest_bMenuVisible         = 0;
    JonesHud_ToggleMenuFromDevice(false);
    JonesHud_OpenInventoryMenu();
    TEST_ASSERT_TRUE(JonesHudTest_bRowActive);
    TEST_ASSERT_TRUE(JonesHudTest_bMenuVisible);

    JonesHudTest_aItems[JONESHUD_MENU_TREASURE_CHEST].id          = JONESHUD_MENU_TREASURE_CHEST;
    JonesHudTest_aItems[JONESHUD_MENU_TREASURE_CHEST].inventoryID = 0;
    JonesHud_apMenuItems[JONESHUD_MENU_TREASURE_CHEST] = &JonesHudTest_aItems[JONESHUD_MENU_TREASURE_CHEST];
    SithWorld world;
    memset(&world, 0, sizeof(world));
    world.state = SITH_WORLD_STATE_INIT_HUD;
    JonesHud_Update(&world);
    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_numRowReset);
    TEST_ASSERT_EQUAL_INT(0, JonesHud_hudState);
    TEST_ASSERT_FALSE(JonesHudTest_bRowActive);
    TEST_ASSERT_FALSE(JonesHud_bRowInventory);

    // A row opened again then a dying player still goes to the game-over dialog.
    JonesHudTest_bMenuVisible = 0;
    JonesHud_ToggleMenuFromDevice(false);
    JonesHud_OpenInventoryMenu();
    TEST_ASSERT_TRUE(JonesHudTest_bRowActive);
    JonesHudTest_playerThing.flags = SITH_TF_DYING;
    JonesHudTest_bAllowGameOverDialog = 1;
    JonesHudTest_bAllowCloseWindow = 1;
    JonesHud_ToggleMenuFromDevice(false);
    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_numGameOverDialogs);
    TEST_ASSERT_EQUAL_INT(1, JonesHudTest_numCloseWindowCalls);
    TEST_ASSERT_FALSE(JonesHudTest_bMenuVisible);
}

TEST_GROUP_RUNNER(JonesHud)
{
    RUN_TEST_CASE(JonesHud, LongDialogCancelThenCloseReleasesThemeBeforeClockResume);
    RUN_TEST_CASE(JonesHud, AcceptedLoadDialogClosesAndReleasesTheTheme);
    RUN_TEST_CASE(JonesHud, FailedLoadDialogLeavesTheMenuThemeOwnedUntilClose);
    RUN_TEST_CASE(JonesHud, FinishedThemeRepeatsOnlyWhileTheMenuIsOpen);
    RUN_TEST_CASE(JonesHud, RepeatedMenuSessionsNeverLeaveAnAudibleThemeInGameplay);
    RUN_TEST_CASE(JonesHud, ReopenDuringClosingDoesNotDuplicateTheTheme);
    RUN_TEST_CASE(JonesHud, FinishedFadeDoesNotRestartWhileMenuIsClosing);
    RUN_TEST_CASE(JonesHud, FailedPlaybackCanRetryAndStillClosesCleanly);
    RUN_TEST_CASE(JonesHud, DisabledOrMissingThemeDoesNotAllocateAudio);
    RUN_TEST_CASE(JonesHud, HudCloseReleasesActiveAndClosingTheme);
    RUN_TEST_CASE(JonesHud, ShutdownReleasesThemeAndClearsItsOwnership);
    RUN_TEST_CASE(JonesHud, MenuCloseKeepsEveryCollapsedColumnBit);
    RUN_TEST_CASE(JonesHud, GetKeyKeepsAcceleratingForTheHeldKey);
    RUN_TEST_CASE(JonesHud, GetKeyIgnoresIdsOutsideTheKeyRange);
    RUN_TEST_CASE(JonesHud, GetKeyReadsTheDpadAndLeftStickInTheModernStyle);
    RUN_TEST_CASE(JonesHud, GetKeyIgnoresTheDpadAndLeftStickInTheClassicStyle);
    RUN_TEST_CASE(JonesHud, ModernMenuSelectReadsTheAButton);
    RUN_TEST_CASE(JonesHud, OpeningMenuSelectsTheRootColumnOnceItHasSlidIn);
    RUN_TEST_CASE(JonesHud, MenuItemInHandRuleCoversHandHeldItems);
    RUN_TEST_CASE(JonesHud, ChoosingAHandHeldItemInHandPutsItAway);
    RUN_TEST_CASE(JonesHud, ActivatingAnInventoryItemEndsTheDrawPoseFirst);
    RUN_TEST_CASE(JonesHud, ChoosingAWeaponFromTheMenuEndsTheDrawPoseFirst);
    RUN_TEST_CASE(JonesHud, SaveAndQuitEndsTheDrawPoseBeforeSaving);
    RUN_TEST_CASE(JonesHud, QuitWithoutSavingDoesNotTouchTheDrawPose);
    RUN_TEST_CASE(JonesHud, UpdateHudLayoutKeepsEdgeAnchorsAtFourByThree);
    RUN_TEST_CASE(JonesHud, UpdateHudLayoutKeepsEdgeAnchorsAtSixteenByNine);
    RUN_TEST_CASE(JonesHud, UpdateHudLayoutAnchorsInsideSafeAreaAtTwentyOneByNine);
    RUN_TEST_CASE(JonesHud, InteractionPromptMapsDrive);
    RUN_TEST_CASE(JonesHud, OverlayIsSuppressedByMenuGameOverAndItemChange);
    RUN_TEST_CASE(JonesHud, OpenOrderMatchesTheOriginalAndRowLeavesTheOriginalUntouched);
    RUN_TEST_CASE(JonesHud, CloseOrderMatchesTheOriginal);
    RUN_TEST_CASE(JonesHud, InventoryKeyRequestsARowCloseAndKeepsTheMenuStateDuringTheFade);
    RUN_TEST_CASE(JonesHud, SharedUseNormalItemEndsTheDrawPoseAndSyncs);
    RUN_TEST_CASE(JonesHud, SharedUseRefusedItemPlaysIndysVoiceAndStillSyncs);
    RUN_TEST_CASE(JonesHud, SharedUseWeaponTypeSelectsAndWaitsWhileMounting);
    RUN_TEST_CASE(JonesHud, BlockedItemPlaysTheShortMenuSound);
    RUN_TEST_CASE(JonesHud, OriginalInventoryRunsWhenTheRowDoesNotApply);
    RUN_TEST_CASE(JonesHud, LevelEndResetsAnOpenRowAndDyingPlayerReachesGameOver);
}

static void JonesHudTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesHud);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesHudTest_RunAllTests);
}
