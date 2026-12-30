#include "JonesMain.h"
#include <Jones3D/Main/JonesFixedTick.h>
#include <Jones3D/Main/JonesGamesaveStep.h>
#include <Jones3D/Main/JonesMainSys.h>
#include <Jones3D/Main/JonesQuickSave.h> // Added: the F5/F8 quick save and load keys
#include <Jones3D/Main/JonesRunLog.h> // Added: what goes into the log file of every run

#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Display/JonesConsole.h>

#include <Jones3D/Display/JonesDisplay.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesHudDpad.h> // Added: the D-pad display state
#include <Jones3D/Display/JonesHealthChoiceGame.h> // Added: the healing item choice
#include <Jones3D/Display/JonesWeaponSlotsGame.h> // Added: the assigned weapon slots
#include <Jones3D/Display/JonesWeaponWheelGame.h> // Added: the weapon wheel's connection
#include <Jones3D/Display/JonesHudIcons.h> // Added
#include <Jones3D/Main/JonesData.h>
#include <Jones3D/Main/JonesDataLocate.h>
#include <Jones3D/Main/JonesFile.h>
#include <Jones3D/Main/JonesLevel.h>
#include <Jones3D/Main/jonesString.h>
#include <Jones3D/Play/jonesCog.h>
#include <Jones3D/Play/JonesControl.h>

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Main/rdroid.h>
#include <rdroid/Primitives/rdFont.h>
#include <rdroid/Raster/rdCache.h>

#include <sith/Dss/sithDSS.h>
#include <sith/Dss/sithGamesave.h>
#include <sith/Devices/sithComm.h>
#include <sith/Devices/sithConsole.h>
#include <sith/Devices/sithSound.h>
#include <sith/Devices/sithSoundMixer.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithRender.h>
#include <sith/Gameplay/sithOverlayMap.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Main/sithString.h>
#include <sith/World/sithModel.h>
#include <sith/World/sithVoice.h>
#include <sith/World/sithWorld.h>

#include <sound/AudioLib.h>
#include <sound/Sound.h>
#include <sound/Driver.h>
#include <sound/DriverOutput.h>

#include <smush/SmushPlay.h>

#include <std/General/std.h>
#include <std/General/stdCircBuf.h>
#include <std/General/stdColor.h>
#include <std/General/stdConfig.h>
#include <std/General/stdEffect.h>
#include <std/General/stdFileUtil.h>
#include <std/General/stdFnames.h>
#include <std/General/stdMath.h>
#include <std/General/stdMemory.h>
#include <std/General/stdPlatform.h>
#include <std/General/stdUserDir.h>
#include <std/General/stdPlatformSys.h>
#include <std/General/stdRunLog.h> // Added
#include <std/General/stdUtil.h>
#include <std/General/std3D.h>
#include <std/General/stdConsole.h>
#include <std/General/stdControl.h>
#include <std/General/stdDisplay.h>
#include <std/General/stdDisplayCapture.h>
#include <std/General/stdWin95.h>

#include <wkernel/wkernel.h>
#include <w32util/wuRegistry.h>

#ifdef J3D_PLATFORM_BABYLON
#include <std/Babylon/stdBabylonLogSink.h>
#endif

#include <stdint.h>
#include <stdlib.h>

// Added: Standalone builds have no retail executable to hold these. *_ResetGlobals sets the starting values.
char JonesMain_g_aErrorBuffer[1024];
tSysHandle JonesMain_g_mainMutex;

#define JONES_FPSPRINT_INTERVAL  2000u // 2 sec

#define JONES_LOGCONSOLE_ERRORCOLOR    STDCONSOLE_COLOR_RED | STDCONSOLE_COLOR_INTENSITY
#define JONES_LOGCONSOLE_WARNINGRCOLOR STDCONSOLE_COLOR_RED | STDCONSOLE_COLOR_GREEN | STDCONSOLE_COLOR_INTENSITY
#define JONES_LOGCONSOLE_STATUSCOLOR   STDCONSOLE_COLOR_RED | STDCONSOLE_COLOR_GREEN | STDCONSOLE_COLOR_BLUE | STDCONSOLE_COLOR_INTENSITY
#define JONES_LOGCONSOLE_DEBUGCOLOR    STDCONSOLE_COLOR_RED | STDCONSOLE_COLOR_GREEN | STDCONSOLE_COLOR_BLUE

static bool JonesMain_bStartup = false; // Added: Init to false

// Added: the render capture requested for this run, owned by the game so it opens after the host
// services exist and closes before they are torn down. Not per-run state: ResetGlobals keeps it.
static const char* JonesMain_pCapturePath;
static const char* JonesMain_pCaptureColumn;

static JonesMainProcessFunc JonesMain_pfCurProcess = NULL; // Added: Init. to NULL
static JonesMainProcessFunc JonesMain_pfProcess    = NULL; // Changed: Set to NULL, OG JonesMain_ProcessGame was assigned
static size_t JonesMain_curLevelNum;

static tHostServices JonesMain_hs = { 0 }; // Added: Init to 0
static JonesState JonesMain_state = { 0 }; // Added: Init to 0
static const char* JonesMain_pDataRelease = NULL; // Added: release named by the startup data check

static bool JonesMain_bRefreshDisplayDevice = false; // Added: Init to false
static bool JonesMain_bVideoModeError       = false; // Added: Init to false
static StdVideoMode JonesMain_curVideoMode;
static StdDisplayEnvironment* JonesMain_pDisplayEnv        = NULL; // Added: Init. to NULL
static StdDisplayEnvironment* JonesMain_pStartupDisplayEnv = NULL; // Added: Init. to NULL

static tCircularBuffer JonesMain_circBuf;

static bool JonesMain_bGamePaused      = false; // Added: Init to false
static bool JonesMain_bAssertTriggered = false; // Added: Init to false

static bool JonesMain_bAppActivated    = false;
static bool JonesMain_bSystemSuspended = false; // Added: Init to false

static bool JonesMain_bPrintFramerate = false; // Added: Init to false
static float JonesMain_frameRate;
static size_t JonesMain_frameCount;
static size_t JonesMain_prevFrameCount;
static uint32_t JonesMain_frameTime;
static uint32_t JonesMain_prevFrameTime;

static bool JonesMain_bPrintQuickSave;
static int JonesMain_curGamesaveState = 0; // Added: Init to 0
static char JonesMain_aNdsFilename[JONESCONFIG_GAMESAVE_FILEPATHSIZE];

static bool JonesMain_bMenuToggled = false; // Added: Init to false
static bool JonesMain_bPauseMenuToggled = false; // Added: Init to false
static size_t JonesMain_aToggleMenuKeyIds[JONESCONTROL_ACTION_MAXBINDS] = { 0 }; // Added: Init to 0

static bool JonesMain_bEndCredits = false; // Added: Init to false
static tSoundHandle JonesMain_hSndCredits;
static tSoundChannelHandle JonesMain_hCreditsMusic = 0; // Added: Init to 0

static bool JonesMain_bSkipIntro;
static int JonesMain_introVideoMode;
static bool JonesMain_bNoProcessWndEvents;
static uint8_t* JonesMain_aIntroMovieColorTable;

void JonesMain_PrintQuickSave(void);

int JonesMain_ProcessWindowEvents(void);
int JonesMain_ProcessGame(void);
void JonesMain_ProcessMenu(void);

void J3DAPI JonesMain_PrintFramerate();

int J3DAPI JonesMain_EnsureLevelFile(const char* pFilename);
int J3DAPI JonesMain_EnsureLevelFileEx(const char* pFilename, bool bFindAll, char* pFoundFilename, size_t filenameSize);
int J3DAPI JonesMain_Restore(const char* pNdsFilePath);

int JonesMain_ProcessStartGame(void);
int JonesMain_ProcessCredits(void);

int J3DAPI JonesMain_Log(int textColor, const char* pText);
int J3DAPI JonesMain_LogError(const char* pFormat, ...);
int J3DAPI JonesMain_LogWarning(const char* pFormat, ...);
int J3DAPI JonesMain_LogStatus(const char* pFormat, ...);
int J3DAPI JonesMain_LogDebug(const char* pFormat, ...);
int J3DAPI JonesMain_NoLog(const char* pFormat, ...); // Added

J3DNORETURN void J3DAPI JonesMain_Assert(const char* pErrorText, const char* pSrcFile, int line);

int J3DAPI JonesMain_IntroMovieBlt565(const SmushBitmap* pBitmap, int a2);
int J3DAPI JonesMain_IntroMovieBlt555(const SmushBitmap* pBitmap, int a2);
int J3DAPI JonesMain_IntroMovieBlt32(const SmushBitmap* pBitmap, int a2);

void JonesMain_InitializeHUD(void);
int J3DAPI JonesMain_SaveHUD(DPID idTo, unsigned int outstream);
int J3DAPI JonesMain_RestoreHUD(const SithMessage* pMsg);

void J3DAPI JonesMain_LoadSettings(StdDisplayEnvironment* pDisplayEnv, JonesState* pConfig);

bool J3DAPI JonesMain_CurDisplaySupportsBPP(const JonesDisplaySettings* pSettings, size_t bpp); // Altered: declared in JonesDevDialogWin32.c for the dev dialog functions that call it from the platform layer

void JonesMain_ResetGlobals(void)
{
    char JonesMain_g_aErrorBuffer_tmp[1024] = "Unknown error";
    memcpy(&JonesMain_g_aErrorBuffer, &JonesMain_g_aErrorBuffer_tmp, sizeof(JonesMain_g_aErrorBuffer));
    memset(&JonesMain_g_mainMutex, 0, sizeof(JonesMain_g_mainMutex));
    JonesMain_pDataRelease = NULL;

    // Added: the run's own state must start over in a second in-process run. The capture request
    // stays set on purpose; JonesBabylon_Run and the headless runner apply it per run.
    JonesMain_bStartup          = false;
    JonesMain_pfCurProcess      = NULL;
    JonesMain_pfProcess         = NULL;
    JonesMain_curLevelNum       = 0;
    JonesMain_bRefreshDisplayDevice = false;
    JonesMain_bVideoModeError   = false;
    JonesMain_pDisplayEnv       = NULL;
    JonesMain_pStartupDisplayEnv = NULL;
    JonesMain_bGamePaused       = false;
    JonesMain_bAssertTriggered  = false;
    JonesMain_bAppActivated     = false;
    JonesMain_bSystemSuspended  = false;
    JonesMain_bPrintFramerate   = false;
    JonesMain_frameRate         = 0.0f;
    JonesMain_frameCount        = 0;
    JonesMain_prevFrameCount    = 0;
    JonesMain_frameTime         = 0;
    JonesMain_prevFrameTime     = 0;
    JonesMain_bPrintQuickSave   = false;
    JonesMain_curGamesaveState  = 0;
    JonesMain_bMenuToggled      = false;
    JonesMain_bPauseMenuToggled = false;
    JonesMain_bEndCredits       = false;
    JonesMain_hSndCredits       = 0;
    JonesMain_hCreditsMusic     = 0;
    JonesMain_bSkipIntro        = false;
    JonesMain_introVideoMode    = 0;
    JonesMain_bNoProcessWndEvents = false;

    STD_ZEROMEM(&JonesMain_hs, sizeof(JonesMain_hs));
    STD_ZEROMEM(&JonesMain_state, sizeof(JonesMain_state));
    STD_ZEROMEM(&JonesMain_curVideoMode, sizeof(JonesMain_curVideoMode));
    STD_ZEROMEM(&JonesMain_circBuf, sizeof(JonesMain_circBuf));
    STD_ZEROMEM(JonesMain_aNdsFilename, sizeof(JonesMain_aNdsFilename));
    STD_ZEROMEM(JonesMain_aToggleMenuKeyIds, sizeof(JonesMain_aToggleMenuKeyIds));

    // Added: M9.20. Drops the previous run's interpolation snapshots; Configure reads the option
    // again in JonesMain_Startup once Jones.cfg is open.
    JonesFixedTick_ResetGlobals();
    JonesQuickSave_ResetGlobals(); // Added: the F5/F8 press edges
}

// Added: where Jones.cfg lives (ADR-0019). "" user directory keeps the original relative path.
bool J3DAPI JonesMain_GetConfigFilePath(char* pOut, size_t outSize)
{
    return stdUserDir_MakePath(pOut, outSize, "Jones.cfg");
}

// Added: only remembers the strings; the capture opens in JonesMain_Startup once the host services
// exist. ResetGlobals deliberately leaves them alone, so the reset order cannot drop the request.
void JonesMain_SetCapture(const char* pPath, const char* pColumn)
{
    JonesMain_pCapturePath   = pPath;
    JonesMain_pCaptureColumn = pColumn;
}

int J3DAPI JonesMain_Startup(const char* lpCmdLine)
{
    JonesMain_bPrintQuickSave = false;
    JonesMain_curLevelNum     = 0;

    memset(&JonesMain_circBuf, 0, sizeof(JonesMain_circBuf));
    memset(JonesMain_aToggleMenuKeyIds, 0, sizeof(JonesMain_aToggleMenuKeyIds)); // Fixed: Fixed the size
    JonesMain_bMenuToggled      = false; // Added
    JonesMain_bPauseMenuToggled = false; // Added

    // Setup process routines
    JonesMain_pfProcess = JonesMain_ProcessGame;
    JonesMainSys_UseGameWindowProc(); // Altered: window proc setting moved to JonesMainSys_UseGameWindowProc

    // Initialize Host services
    stdPlatform_InitServices(&JonesMain_hs);
    JonesRunLog_Install(&JonesMain_hs, /*bDetailed=*/false, JONES_LOGLEVEL_NORMAL); // Added

    stdStartup(&JonesMain_hs);
#ifdef J3D_PLATFORM_BABYLON
    // Added: the host services exist now, so write the Babylon records buffered while the platform
    // was created and opened its gamepads.
    stdBabylon_FlushLogSink();
#endif
    rdSetServices(&JonesMain_hs);
    sithSetServices(&JonesMain_hs);
    sithSound_Initialize(&JonesMain_hs);

    // Added: the host services exist now and no renderer call has happened yet, so the capture can
    // open and record the whole run. The writer keeps the file services of this moment, so the
    // JonesFile swap later cannot change the functions behind the capture's handle.
    if ( JonesMain_pCapturePath
        && !stdDisplayCapture_Open(JonesMain_pCapturePath, JonesMain_pCaptureColumn) )
    {
        JonesMain_LogErrorToFile("Couldn't open the render capture file.");
        JonesMain_CloseWindow();
        return 1;
    }

    // Fixed: Move initialization of JonesMain_circBuf here in case there is engine error and exiting happens sooner
    stdCircBuf_New(&JonesMain_circBuf, 4, 128);

    JonesDisplay_UpdateDualScreenWindowSize(&JonesMain_state.displaySettings);
    JonesFile_Startup(&JonesMain_hs);

    if ( wuRegistry_StartupLocalMachine("Software\\LucasArts Entertainment Company LLC\\Indiana Jones and the Infernal Machine\\v1.0") )
    {
        JonesMain_LogErrorToFile("Couldn't open the registry.");
        JonesMain_CloseWindow();
        return 1;
    }

    // Added: Initialize new config module
    // Added: Register the registry-based fallback reader so stdConfig no longer depends on w32util directly.
    const StdConfigFallback fallback = { wuRegistry_HasStarted, wuRegistry_GetInt, wuRegistry_GetFloat, wuRegistry_GetStr };
    stdConfig_SetFallback(&fallback);

    // Added: Jones.cfg lives in the user directory; the old one in the working directory is copied
    // there once, before the config opens, so settings survive the move (ADR-0019).
    char aConfigPath[STDUSERDIR_MAXPATH] = { 0 };
    if ( !JonesMain_GetConfigFilePath(aConfigPath, sizeof(aConfigPath)) )
    {
        JonesMain_LogErrorToFile("The user directory path is too long for Jones.cfg.");
        JonesMain_CloseWindow();
        return 1;
    }

    if ( stdUserDir_GetPath()[0] != '\0'
        && stdUserDir_CopyFileIfMissing("Jones.cfg", "Jones.cfg") )
    {
        STDLOG_STATUS("user dir: copied the legacy Jones.cfg to '%s'\n", aConfigPath);
    }

    if ( !stdConfig_Startup(aConfigPath) )
    {
        JonesMain_LogErrorToFile("Couldn't open the config file.");
        JonesMain_CloseWindow();
        return 1;
    }

    // Added: M9.20. The fixed-tick option needs Jones.cfg, and this is the first point after it
    // opens. QOL-off/Retail builds ignore the key; the headless --fixed-tick override, when set,
    // wins over it.
    JonesFixedTick_Configure();

    stdConfig_GetString(SITH_CFG_INSTALLPATH, JonesMain_state.aInstallPath, STD_ARRAYLEN(JonesMain_state.aInstallPath), "");
    stdConfig_GetString(JONESCONFIG_CFG_SOURCEPATH, JonesMain_state.aCDPath, STD_ARRAYLEN(JonesMain_state.aCDPath), "");

    std3D_SetFindAllDevices(stdConfig_GetBool(JONESDISPLAY_CFG_GRAPHICS_ALLDEVICES, false));

    // Added: find the player's game data before JonesFile opens the archives (ADR-0021, M8.4).
    // installPath from Jones.cfg is one of the candidates; the found folder becomes this run's
    // install path. Only a folder chosen in the folder picker is written back to Jones.cfg.
    JonesDataLocateResult locateResult;
    if ( !JonesDataLocate_Startup(JonesMain_state.aInstallPath, &locateResult) )
    {
        JonesMain_CloseWindow();
        return 1;
    }

    // Altered: room for long data paths (M8 wizard). The installed data lives in a Resource
    // subfolder, so the install path must leave room for that join and the file name below it.
    if ( strlen(locateResult.aInstallPath) + sizeof("\\Resource") + 32 > sizeof(JonesMain_state.aInstallPath) )
    {
        JonesMain_LogErrorToFile("The game data path is too long.");
        JonesMain_CloseWindow();
        return 1;
    }

    STD_STRCPY(JonesMain_state.aInstallPath, locateResult.aInstallPath);

    // Added: check the data now that it is known (ADR-0021). An unknown release is a warning and
    // the game continues; a known release is logged by name.
    char aDataCheckPath[STDUSERDIR_MAXPATH + 32] = { 0 };
    if ( !stdUserDir_MakePath(aDataCheckPath, sizeof(aDataCheckPath), "datacheck.txt") )
    {
        aDataCheckPath[0] = '\0';
    }

    STDLOG_STATUS("Checking the game data...\n");
    JonesDataReport dataReport;
    JonesData_CheckDir(locateResult.aResourceDir, aDataCheckPath[0] ? aDataCheckPath : NULL, &dataReport);
    JonesData_LogReport(&dataReport);
    JonesMain_pDataRelease = dataReport.pRelease;

    JonesFile_Open(&JonesMain_hs, JonesMain_state.aInstallPath, JonesMain_state.aCDPath);

    if ( jonesString_Startup() )
    {
        JonesMain_LogErrorToFile("Could not open game text.");
        JonesMain_CloseWindow();
        return 1;
    }

    if ( sithString_Startup() )
    {
        const char* pErrorText = jonesString_GetString("JONES_STR_SITHERROR");
        if ( pErrorText )
        {
            JonesMain_LogErrorToFile(pErrorText);
        }

        JonesMain_CloseWindow();
        return 1;
    }

    JonesMain_pDisplayEnv = std3D_BuildDisplayEnvironment();
    if ( !JonesMain_pDisplayEnv )
    {
        const char* pErrorText = jonesString_GetString("JONES_STR_DISPLAYERROR");
        if ( pErrorText )
        {
            JonesMain_LogErrorToFile(pErrorText);
        }

        JonesMain_CloseWindow();
        return 1;
    }

    JonesDisplay_EnableDualMonitor(1);
    JonesDisplay_UpdateDualScreenWindowSize(&JonesMain_state.displaySettings);

    JonesMain_LoadSettings(JonesMain_pDisplayEnv, &JonesMain_state);

    sithSound_StartupSound();
    if ( sithSound_Startup(JonesMain_state.soundSettings.b3DHWSupport) )
    {
        const char* pErrorText = jonesString_GetString("JONES_STR_SOUNDERROR");
        if ( pErrorText )
        {
            JonesMain_LogErrorToFile(pErrorText);
        }
    }

    float defaultVol = Sound_GetMaxVolume();
    JonesMain_state.soundSettings.maxSoundVolume = stdConfig_GetFloat(JONESCONFIG_CFG_SOUND_VOLUME, defaultVol);
    stdConfig_SetFloat(JONESCONFIG_CFG_SOUND_VOLUME, JonesMain_state.soundSettings.maxSoundVolume);

    Sound_SetMaxVolume(JonesMain_state.soundSettings.maxSoundVolume);
    SmushPlay_SetGlobalVolume((size_t)(JonesMain_state.soundSettings.maxSoundVolume * 127.0f)); // TODO: Can be removed as it's being set in PlayIntroMovie

    // Handle start mode
    int bSuccess    = 0;
    bool bPlayIntro = true;
    bool bShowMainMenu = false; // Added: the menu needs the display, so it runs after startup (ADR-0026)
    // Altered: the in-game Load, Sound and Display screens cannot run before the display opens,
    // unlike the Win32 dialogs, so the windowed Babylon build defers them until then.
    bool bShowLoadDialog        = false;
    bool bShowSoundSettings     = false;
    bool bShowDisplaySettings   = false;
    switch ( JonesMain_state.startMode )
    {
        case JONES_STARTMODE_STARTGAME:
        {
            sscanf_s(lpCmdLine, "%" J3D_SCN_SIZE, &JonesMain_curLevelNum);
            if ( !JonesLevel_IsValidLevelNum(JonesMain_curLevelNum) ) // Fixed out of bound read by setting the upper bound to equal or greater
            {
                JonesMain_curLevelNum = JONESLEVEL_FIRSTLEVELNUM;
            }

            STD_STRCPY(JonesMain_state.aCurLevelFilename, JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].pFilename);
            bSuccess = 1;

        } break; // start game

        case JONES_STARTMODE_LOADGAME:
        {
            // Altered: the in-game Load screen needs the display, so the windowed Babylon build
            // runs it after startup; the other columns keep the original early dialog.
            if ( jonesConfig_DefersStartMode(JONES_STARTMODE_LOADGAME) )
            {
                bShowLoadDialog = true;
                break;
            }

            if ( jonesConfig_GetLoadGameFilePath(stdWin95_GetWindow(), JonesMain_aNdsFilename) != 1 )
            {
                return 1;
            }

            // Skip intro video
            bPlayIntro = false;

        } break; // Start game

        case JONES_STARTMODE_SOUNDSETTINGS:
        {
            // Altered: the in-game Sound screen needs the display; defer it in the windowed column.
            if ( jonesConfig_DefersStartMode(JONES_STARTMODE_SOUNDSETTINGS) )
            {
                bShowSoundSettings = true;
                break;
            }

            bSuccess = jonesConfig_ShowSoundSettingsDialog(stdWin95_GetWindow(), &JonesMain_state.soundSettings);
            return 1; // exit
        }

        case JONES_STARTMODE_DISPLAYSETTINGS:
        {
            // Altered: the in-game Display screen needs the display; defer it in the windowed column.
            if ( jonesConfig_DefersStartMode(JONES_STARTMODE_DISPLAYSETTINGS) )
            {
                bShowDisplaySettings = true;
                break;
            }

            bSuccess = jonesConfig_ShowDisplaySettingsDialog(stdWin95_GetWindow(), JonesMain_pDisplayEnv, &JonesMain_state.displaySettings);
            return 1; // exit
        }

        case JONES_STARTMODE_MAINMENU: // Added: shown once the display and sound are up
        {
            bShowMainMenu = true;
        } break;

        default: // Developer dialog
        {
            if ( JonesMain_ShowDevDialog(stdWin95_GetWindow(), &JonesMain_state) != 1 )
            {
                return 1; // exit
            }
        } break;
    };

    // Start game

    // Init jones vars

    JonesDisplay_EnableDualMonitor(JonesMain_state.displaySettings.bDualMonitor);

    // Init output mode
    switch ( JonesMain_state.outputMode )
    {
        case JONES_OUTPUTMODE_CONSOLE:
        {
            switch ( JonesMain_state.logLevel )
            {
                case JONES_LOGLEVEL_ERROR:
                    JonesMain_hs.pErrorPrint = JonesMain_LogError;
                    break;
                case JONES_LOGLEVEL_NORMAL:
                    JonesMain_hs.pErrorPrint   = JonesMain_LogError;
                    JonesMain_hs.pWarningPrint = JonesMain_LogWarning; // Added
                    JonesMain_hs.pStatusPrint  = JonesMain_LogStatus;  // Changed: OG stdConsolePrintf
                    break;
                case JONES_LOGLEVEL_VERBOSE:
                    JonesMain_hs.pErrorPrint   = JonesMain_LogError;
                    JonesMain_hs.pWarningPrint = JonesMain_LogWarning; // Added
                    JonesMain_hs.pStatusPrint  = JonesMain_LogStatus;  // Changed: OG stdConsolePrintf
                    JonesMain_hs.pDebugPrint   = JonesMain_LogDebug;   // Changed: OG stdConsolePrintf
                    break;
                default:
                    break; // No logging
            };

            // Startup console
            stdConsole_Startup("Debug", STDCONSOLE_COLOR_RED | STDCONSOLE_COLOR_BLUE | STDCONSOLE_COLOR_GREEN, /*bShowMinimized=*/0); // White text

        } break;

        case JONES_OUTPUTMODE_LOGFILE:
        {
            // Altered: the run log (stdRunLog.h) writes JonesLog.txt in every mode; this one gives it more detail.
            switch ( JonesMain_state.logLevel )
            {
                case JONES_LOGLEVEL_ERROR:
                    JonesMain_hs.pErrorPrint  = JonesMain_LogError;
                    break;
                case JONES_LOGLEVEL_NORMAL:
                    JonesMain_hs.pErrorPrint  = JonesMain_LogError;
                    JonesMain_hs.pWarningPrint = JonesMain_LogWarning; // Added
                    JonesMain_hs.pStatusPrint = JonesMain_LogStatus;   // Changed: OG JonesMain_FilePrintf
                    break;
                case JONES_LOGLEVEL_VERBOSE:
                    JonesMain_hs.pErrorPrint  = JonesMain_LogError;
                    JonesMain_hs.pWarningPrint = JonesMain_LogWarning; // Added
                    JonesMain_hs.pStatusPrint = JonesMain_LogStatus;   // Changed: OG JonesMain_FilePrintf
                    JonesMain_hs.pDebugPrint  = JonesMain_LogDebug;    // Changed: OG JonesMain_FilePrintf
                    break;
                default:
                    break; // No logging
            };
        } break;

        default: // JONES_OUTPUTMODE_NONE
        {
            switch ( JonesMain_state.logLevel )
            {
                // TODO: why nothing is set for normal mode??
                //       Note in this case the default log is used that was set in stdPlatform_InitServices
                case JONES_LOGLEVEL_VERBOSE:
                    JonesMain_hs.pDebugPrint = JonesMain_hs.pStatusPrint; // ???
                    // Fallthrough
                case JONES_LOGLEVEL_ERROR:
                    JonesMain_hs.pMessagePrint = JonesMain_NoLog;
                    JonesMain_hs.pStatusPrint  = JonesMain_NoLog;
                    JonesMain_hs.pWarningPrint = JonesMain_NoLog;
                    JonesMain_hs.pDebugPrint   = JonesMain_NoLog;
                    JonesMain_hs.pErrorPrint   = JonesMain_LogError;
                    break;
                default:
                    break; // No logging
            };
        } break;
    };

    // Added: the functions set above need the run log in front of them again.
    JonesRunLog_Install(&JonesMain_hs, JonesMain_state.outputMode == JONES_OUTPUTMODE_LOGFILE, JonesMain_state.logLevel);
    JonesRunLog_WriteSettings();

    // Set assert handler
    JonesMain_hs.pAssert = JonesMain_Assert;

    // Startup modules and load level

    // Added: name the build's version in the first startup log line.
    STDLOG_DEBUG("Starting up Indiana Jones and the Infernal Machine (" J3D_VERSION_FULL ").\n");

    stdEffect_Startup();
    rdStartup();

    if ( sithStartup() )
    {
        const char* pErrorText = jonesString_GetString("JONES_STR_SITHSTARTERROR");
        if ( pErrorText )
        {
            JonesMain_LogErrorToFile(pErrorText);
        }

        JonesMain_CloseWindow();
        return 1;
    }

    // Init save game callbacks
    sithSetOpenCallback(JonesMain_InitializeHUD);
    sithGamesave_SetSaveGameCallback(JonesMain_SaveHUD);
    sithMessage_RegisterFunction(SITHDSS_HUDSTATE, JonesMain_RestoreHUD);

    if ( JonesConsole_Startup() )
    {
        const char* pErrorText = jonesString_GetString("JONES_STR_CONSOLEERROR");
        if ( pErrorText )
        {
            JonesMain_LogErrorToFile(pErrorText);
        }

        JonesMain_CloseWindow();
        return 1;
    }

    if ( JonesHud_Startup() )
    {
        const char* pErrorText = jonesString_GetString("JONES_STR_CTRLERROR");
        if ( pErrorText )
        {
            JonesMain_LogErrorToFile(pErrorText);
        }

        JonesMain_CloseWindow();
        return 1;
    }

    // Init debug flags
    sithMain_g_sith_mode.debugModeFlags = 0;
    if ( JonesMain_state.bDevMode )
    {
        sithMain_g_sith_mode.debugModeFlags |= SITHDEBUG_INEDITOR;
    }

    if ( JonesDisplay_Startup(&JonesMain_state.displaySettings) )
    {
        // Error starting display module with set video mode, try setting default video mode

        JonesDisplay_SetDefaultVideoMode(JonesMain_pDisplayEnv, &JonesMain_state.displaySettings);
        if ( JonesMain_state.displaySettings.displayDeviceNum == -1 )
        {
            // Error setting default video mode
            char aErrorText[128] = { 0 };
            const char* pErrorText = jonesString_GetString("JONES_STR_NO3DCARD");
            STD_FORMAT(aErrorText, "%s", pErrorText);

            jonesConfig_ShowMessageDialog(stdWin95_GetWindow(), "JONES_STR_3D_DEVICE", aErrorText, 136);
            JonesMain_CloseWindow();
            return 1;
        }

        // There was no error in setting default mode, lets try starting default module
        if ( JonesDisplay_Startup(&JonesMain_state.displaySettings) )
        {
            // Nope it won't budge, we have no option but to quit the game
            const char* pErrorText = jonesString_GetString("JONES_STR_DISPLAYERROR");
            if ( pErrorText )
            {
                JonesMain_LogErrorToFile(pErrorText);
            }

            JonesMain_CloseWindow(); // Quit game
            return 1;
        }
    }

    JonesRunLog_WriteDisplay(); // Added

    if ( JonesControl_Startup() )
    {
        const char* pErrorText = jonesString_GetString("JONES_STR_CTRLERROR");
        if ( pErrorText )
        {
            JonesMain_LogErrorToFile(pErrorText);
        }

        JonesMain_CloseWindow();
        return 1;
    }

    if ( JonesConsole_Open() )
    {
        const char* pErrorText = jonesString_GetString("JONES_STR_CONSOLEERROR");
        if ( pErrorText )
        {
            JonesMain_LogErrorToFile(pErrorText);
        }

        JonesMain_CloseWindow();
        return 1;
    }

    if ( jonesCog_Startup() )
    {
        const char* pErrorText = jonesString_GetString("JONES_STR_COGERROR");
        if ( pErrorText )
        {
            JonesMain_LogErrorToFile(pErrorText);
        }

        JonesMain_CloseWindow();
        return 1;
    }

    // Altered: the windowed Babylon build runs the Load and settings start modes here, once the
    // display and sound are up, exactly where the main menu runs. Their return values and exits
    // match the original dialogs. The headless and Null columns never take these flags.
    if ( bShowLoadDialog )
    {
        if ( jonesConfig_GetLoadGameFilePath(stdWin95_GetWindow(), JonesMain_aNdsFilename) != 1 )
        {
            return 1; // cancel exits, as the original did
        }

        // Skip intro video
        bPlayIntro = false;
    }
    else if ( bShowSoundSettings )
    {
        bSuccess = jonesConfig_ShowSoundSettingsDialog(stdWin95_GetWindow(), &JonesMain_state.soundSettings);
        return 1; // exit
    }
    else if ( bShowDisplaySettings )
    {
        bSuccess = jonesConfig_ShowDisplaySettingsDialog(stdWin95_GetWindow(), JonesMain_pDisplayEnv, &JonesMain_state.displaySettings);
        return 1; // exit
    }

    // Added: the main menu replaces the launcher (ADR-0026). New Game takes the start path of
    // mode 0 with the first level and plays the intro; Load takes the load path of mode 1 and
    // skips it; Quit exits like the developer dialog's cancel.
    if ( bShowMainMenu )
    {
        // Added: the first start, after the setup wizard and the game window and before the main
        // menu, calibrates the scene's brightness once. The Babylon windowed column shows it when
        // engine.renderer.brightness is missing from Jones.cfg; the headless and Null columns do
        // nothing.
        (void)jonesConfig_ShowBrightnessCalibrationIfUnset(stdWin95_GetWindow());

        const int menuResult = jonesConfig_ShowMainMenu(stdWin95_GetWindow(), &JonesMain_state,
            JonesMain_aNdsFilename);
        if ( menuResult == JONES_MAINMENU_NEWGAME )
        {
            JonesMain_state.startMode = JONES_STARTMODE_STARTGAME;
            JonesMain_curLevelNum     = JONESLEVEL_FIRSTLEVELNUM;
            STD_STRCPY(JonesMain_state.aCurLevelFilename,
                JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].pFilename);
            bPlayIntro = true;
        }
        else if ( menuResult == JONES_MAINMENU_LOADGAME )
        {
            JonesMain_state.startMode = JONES_STARTMODE_LOADGAME;
            bPlayIntro = false;
        }
        else
        {
            // Altered: a main-menu Quit is a user quit, not a startup failure. Request the same
            // close a window close does, and return a result the windowed entry can tell apart
            // from a real failure (JonesMain_CloseWindow also requests a close on every failure).
            JonesMainSys_PostCloseMessage();
            return JONESMAIN_STARTUP_USERQUIT;
        }
    }

    // Play intro video
    if ( bPlayIntro && JonesMain_PlayIntroMovie() )
    {
        // Error playing intro movie
        return 1;
    }

    // Finish playing intro video, now load static resource level

    // Set load screen for loading static world
    if ( JonesMain_state.startMode == JONES_STARTMODE_LOADGAME )
    {
        JonesMain_Restore(JonesMain_aNdsFilename);
    }
    else
    {
        JonesMain_UpdateLevelNum();
        JonesDisplay_OpenLoadScreen( // TODO: what if ndy file?
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].pMatFilename,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineStart.x,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineStart.y,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineEnd.x,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineEnd.y,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].bPrimaryMusicTheme
        );
    }

    // Load Static level
    char aStaticFilename[64];
    STD_STRCPY(aStaticFilename, "Jones3DSTATIC");
    // Fixed: Use bounded extension replacement for the fixed-size path buffer.
    stdFnames_ChangeExtEx(aStaticFilename, STD_ARRAYLEN(aStaticFilename), "cnd");

    if ( sithOpenStatic(aStaticFilename) )
    {
        // Fixed: Use bounded extension replacement for the fixed-size path buffer.
        stdFnames_ChangeExtEx(aStaticFilename, STD_ARRAYLEN(aStaticFilename), "ndy");
        if ( sithOpenStatic(aStaticFilename) )
        {
            // Error loading static level
            const char* pErrorText = jonesString_GetString("JONES_STR_STATICERROR");
            if ( pErrorText )
            {
                JonesMain_LogErrorToFile(pErrorText);
            }

            JonesMain_CloseWindow(); // quit game
            return 1;
        }
    }

    // Finished loading static resource level
    JonesDisplay_CloseLoadScreen();

    // Open HUD
    if ( JonesHud_Open() )
    {
        // Error opening HUD
        const char* pErrorText = jonesString_GetString("JONES_STR_HUDERROR");
        if ( pErrorText )
        {
            JonesMain_LogErrorToFile(pErrorText);
        }

        JonesMain_CloseWindow();
        return 1;
    }

    // Load level
    if ( JonesMain_Open() )
    {
        // Error opening level
        const char* pFormat = jonesString_GetString("JONES_STR_OPENERROR");
        if ( pFormat )
        {
            char aErrorText[128] = { 0 };
            STD_FORMAT(aErrorText, pFormat, JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].pName);
            JonesMain_LogErrorToFile(aErrorText);
        }

        JonesMain_CloseWindow();
        return 1;
    }

    // Success starting game
    JonesMain_bStartup = true;
    return 0;
}

bool JonesMain_IsProcessingWindowEvents(void)
{
    return JonesMain_pfProcess == JonesMain_ProcessWindowEvents;
}

void JonesMain_OnQuickSaveTextTimer(void)
{
    JonesMain_bPrintQuickSave = false;
}

void JonesMain_OnQuickSaveKey(tSysWindow hWnd)
{
    if ( !jonesCog_g_bEnableGamesave || jonesCog_g_bMenuVisible || sithWorld_g_bLoading )
    {
        return;
    }

    char aFilename[JONESCONFIG_GAMESAVE_FILEPATHSIZE]; // Altered: room for user-directory paths (M8.2b)
    const char* pQSPrefix = sithGetQuickSaveFilePrefix();
    STD_FORMAT(aFilename, "%s.%s", pQSPrefix, "nds");

    char aPath[JONESCONFIG_GAMESAVE_FILEPATHSIZE]; // Altered: room for user-directory paths (M8.2b)
    const char* pSaveGamesDir = sithGetSaveGamesDir();
    if ( pSaveGamesDir[0] == '\0' )
    {
        STDLOG_ERROR("JonesMain: the save directory is unavailable.\n");
        return;
    }

    if ( strlen(pSaveGamesDir) + strlen(aFilename) + 2u > sizeof(aPath) )
    {
        STDLOG_ERROR("JonesMain: the quick save path is too long for '%s'.\n", aFilename);
        return;
    }

    STD_MAKEPATH(aPath, pSaveGamesDir, aFilename);

    JonesHud_RestoreTreasuresStatistics();

    // Note, JonesMain_ProcessGamesaveState shows error message box in case of game save error
    if ( !sithGamesave_Save(aPath, 1) )
    {
        // Success

        //tSoundHandle hSnd = Sound_GetSoundHandle(0x804F);
        tSoundHandle hSnd = Sound_GetSoundHandle(SITHWORLD_STATICINDEX(79));  // 79 - inv_quicksave.wav
        sithSoundMixer_PlaySound(hSnd, 1.0f, 0.0f, (SoundPlayFlag)0);

        // Print quicksave text to screen and set text hide timer
        JonesMain_bPrintQuickSave = true;
        // Altered: the frame loop draws the text inside the scene after this call; drawing it
        // here was outside a scene and before the fixed-tick draw pose.
        JonesMainSys_StartQuickSaveTimer(hWnd); // Altered: SetTimer now lives in JonesMainSys_StartQuickSaveTimer (1 sec)
    }
}

void JonesMain_OnQuickLoadKey(void)
{
    if ( !jonesCog_g_bEnableGamesave || jonesCog_g_bMenuVisible || sithWorld_g_bLoading )
    {
        return;
    }

    const int bEnableGamesave = jonesCog_g_bEnableGamesave; // Added: restore the exact prior flag
    jonesCog_g_bEnableGamesave = 0;

    char aFilename[JONESCONFIG_GAMESAVE_FILEPATHSIZE]; // Altered: room for user-directory paths (M8.2b)
    const char* pQSPrefix = sithGetQuickSaveFilePrefix();
    STD_FORMAT(aFilename, "%s.%s", pQSPrefix, "nds");

    char aPath[JONESCONFIG_GAMESAVE_FILEPATHSIZE]; // Altered: room for user-directory paths (M8.2b)
    const char* pSaveGamesDir = sithGetSaveGamesDir();
    if ( pSaveGamesDir[0] == '\0' )
    {
        STDLOG_ERROR("JonesMain: the save directory is unavailable.\n");
        jonesCog_g_bEnableGamesave = bEnableGamesave;
        return;
    }

    if ( strlen(pSaveGamesDir) + strlen(aFilename) + 2u > sizeof(aPath) )
    {
        STDLOG_ERROR("JonesMain: the quick save path is too long for '%s'.\n", aFilename);
        jonesCog_g_bEnableGamesave = bEnableGamesave;
        return;
    }

    STD_MAKEPATH(aPath, pSaveGamesDir, aFilename);

    FILE* pFile = NULL;
    if ( fopen_s(&pFile, aPath, "r") == 0 && pFile )
    {
        fclose(pFile); // Looks like the file exists, so we can close it here

        if ( sithGamesave_LoadLevelFilename(aPath, NULL) != 0 )
        {
            // Altered: the original fell back to the last save file; F8 must never load a save
            // the player did not ask for. Keep the damaged quick save's path in the error and
            // leave the current level running.
            const char* pErrorFormat = jonesString_GetString("JONES_STR_LOADERROR");
            if ( pErrorFormat )
            {
                char aErrorText[128] = { 0 };
                STD_FORMAT(aErrorText, pErrorFormat, aPath);
                JonesMain_LogErrorToFile(aErrorText);
            }
            jonesCog_g_bEnableGamesave = bEnableGamesave; // Fixed: Re-enable saves after a failed load
            return;
        }

        if ( sithCamera_g_pCurCamera )
        {
            sithCamera_ResetAllCameras();
        }

        if ( sithGamesave_Restore(aPath, /*bNotifyCog*/1) )
        {
            // Altered: a failed quick load keeps the current level running instead of closing
            // the game; with a current world Restore only checks the file and queues it, so
            // nothing has been unloaded yet.
            const char* pErrorFormat = jonesString_GetString("JONES_STR_LOADERROR");
            if ( pErrorFormat )
            {
                char aErrorText[128] = { 0 };
                STD_FORMAT(aErrorText, pErrorFormat, aPath);
                JonesMain_LogErrorToFile(aErrorText);
            }

            jonesCog_g_bEnableGamesave = bEnableGamesave; // Fixed: Re-enable saves after a failed restore
            return;
        }

        // Success
        jonesCog_g_bEnableGamesave = bEnableGamesave; // Fixed: saves work again after the quick load
        JonesHud_RestoreGameStatistics();
    }
    else
    {
        jonesCog_g_bEnableGamesave = bEnableGamesave; // Fixed: Restore saves when there is no quicksave to load
    }
}

void JonesMain_OnScreenshotKey(void)
{
    sithMakeDirs();
    sithRender_MakeScreenShot();
}

void JonesMain_PrintQuickSave(void)
{
    const rdFont* pFont = sithVoice_GetTextFont();
    if ( JonesMain_bPrintQuickSave && pFont )
    {
        const char* pText = jonesString_GetString("JONES_STR_QUICKSAVE");
        if ( pText )
        {
            float posY = 0.5f - rdFont_GetNormY((float)pFont->fontSize);

            rdFontColor fontColor;
            rdVector_Set4(&fontColor[0], 1.0f, 0.0f, 0.0f, 1.0f);
            rdVector_Set4(&fontColor[1], 1.0f, 0.0f, 0.0f, 1.0f);
            rdVector_Set4(&fontColor[2], 1.0f, 1.0f, 0.0f, 1.0f);
            rdVector_Set4(&fontColor[3], 1.0f, 1.0f, 0.0f, 1.0f);

            rdFont_SetFontColor(fontColor);
            rdFont_DrawTextLine(pText, 0.5f, posY, rdCamera_g_pCurCamera->pFrustum->nearPlane, pFont, 1);
        }
    }
}

void J3DAPI JonesMain_OnAppActivate(tSysWindow hWnd, int bActivated)
{
    if ( !JonesMain_pfCurProcess )
    {
        JonesMain_pfCurProcess = JonesMain_pfProcess;
    }

    if ( bActivated )
    {
        if ( !JonesMain_bAppActivated )
        {
            if ( !JonesMain_state.displaySettings.bWindowMode )
            {
                JonesMainSys_ShowWindow(hWnd); // Altered: ShowWindow moved to JonesMainSys_ShowWindow
            }

            JonesDisplay_UpdateDualScreenWindowSize(&JonesMain_state.displaySettings);
            // Fixed: Changed the order of following 2 calls
            //        OG refresh was called before ResetTextureCache
            // Note: std3D_ResetTextureCache, not needed in Dx9 case since refresh will signal texture cache reset
            std3D_ResetTextureCache();
            stdDisplay_Refresh(1);

            if ( sithWorld_g_pCurrentWorld )
            {
                sithWorld_g_pCurrentWorld->state |= SITH_WORLD_STATE_UPDATE_FOG;
            }

            JonesDisplay_UpdateDualScreenWindowSize(&JonesMain_state.displaySettings);
        }

        if ( JonesMain_pfCurProcess )
        {
            JonesMain_pfProcess = JonesMain_pfCurProcess;
            JonesMain_pfCurProcess = false;
        }

        JonesMain_bAppActivated = true;
    }
    else
    {
        JonesMain_pfProcess = JonesMain_ProcessWindowEvents;
        stdDisplay_Refresh(0);
        JonesMain_bAppActivated = false;
    }

    if ( !stdControl_SetActivation(bActivated) )
    {
        if ( bActivated )
        {
            stdControl_ShowMouseCursor(0);
        }
        else
        {
            stdControl_ShowMouseCursor(1);
        }
    }
}

void JonesMain_OnChar(char chr)
{
    if ( JonesConsole_g_bVisible )
    {
        // Added: Escape typed into the open console closes it. It arrives on the key's release, so the
        // pause key is not held any more when the game reads its keys again.
        if ( chr == 0x1B )
        {
            JonesConsole_HideConsole();
            return;
        }

        JonesConsole_HandelChar(chr);
    }
}

void JonesMain_OnSystemSuspend(tSysWindow hWnd)
{
    JonesMain_bSystemSuspended = true;
    JonesMain_bSkipIntro       = true;
    JonesMain_OnAppActivate(hWnd, 0);
}

void JonesMain_OnSystemResume(tSysWindow hWnd)
{
    JonesMain_bSystemSuspended = false;
    JonesMain_bSkipIntro       = true;
    JonesMain_OnAppActivate(hWnd, 1);
}

void JonesMain_Shutdown(void)
{
    if ( JonesMain_aIntroMovieColorTable )
    {
        stdMemory_Free(JonesMain_aIntroMovieColorTable);
    }

    JonesMain_aIntroMovieColorTable = NULL;

    // Added: M9.20. Release the interpolation snapshots while the memory tracker is still up.
    JonesFixedTick_ResetGlobals();

    JonesMainSys_ClearWindowProc(); // Altered: window proc clearing moved to JonesMainSys_ClearWindowProc

    if ( JonesMain_pDisplayEnv )
    {
        std3D_FreeDisplayEnvironment(JonesMain_pDisplayEnv);
        JonesMain_pDisplayEnv = NULL;
    }

    JonesMain_Close();
    JonesHud_Close();
    JonesHudIcons_Shutdown(); // Added: free the flat item icons with the HUD.
    sithCloseStatic();

    jonesCog_Shutdown();
    JonesControl_Shutdown();
    JonesConsole_Close();

    JonesDisplay_Shutdown();
    JonesDisplay_CloseLoadScreen();

    JonesHud_Shutdown();
    JonesConsole_Shutdown();

    sithString_Shutdown();
    jonesString_Shutdown();

    sithShutdown();
    rdShutdown();

    stdEffect_Shutdown();
    stdCircBuf_Free(&JonesMain_circBuf);

    if ( JonesMain_state.outputMode == JONES_OUTPUTMODE_CONSOLE )
    {
        stdConsole_Shutdown();
    }

    sithSound_Shutdown();
    sithSound_ShutdownSound();

    JonesFile_Close();
    stdConfig_Shutdown(); // Added
    wuRegistry_Shutdown();
    JonesFile_Shutdown();

    // Added: close the render capture while the host services still exist; no-op when not open.
    stdDisplayCapture_Close();

    stdShutdown();
    sithSound_Uninitialize();
    sithClearServices();
    rdClearServices();
    stdPlatform_ClearServices(&JonesMain_hs);

    JonesMain_bStartup = false;

    if ( JonesMain_g_mainMutex )
    {
        JonesMainSys_CloseHandle(JonesMain_g_mainMutex);
    }
}

void JonesMain_PauseGame(void)
{
    if ( !JonesMain_bGamePaused )
    {
        sithTime_Pause();
        Sound_Pause();
        JonesMain_bGamePaused = true;
    }
}

void JonesMain_ResumeGame(void)
{
    if ( JonesMain_bGamePaused )
    {
        sithTime_Resume();
        Sound_Resume();
        JonesMain_bGamePaused = false;

        // Added: the button that resumed the game (A on Resume, B or A in the inventory) must not
        // also act in the game, such as jumping.
        sithControl_AwaitKeyRelease();
    }
}

int JonesMain_IsGamePaused(void)
{
    return JonesMain_bGamePaused != 0;
}

// Added: the game's activation state for the weapon wheel's focus input.
bool JonesMain_IsAppActive(void)
{
    return JonesMain_bAppActivated;
}

int JonesMain_Process(void)
{
    // Added: the graphics card is gone and nothing can be drawn, so the run ends like a closed window.
    if ( stdDisplay_IsDeviceLost() )
    {
        return 1;
    }

    return JonesMain_pfProcess();
}

int JonesMain_ProcessWindowEvents(void)
{
    return wkernel_ProcessEvents();
}

int JonesMain_ProcessGame(void)
{
    if ( JonesMain_bSystemSuspended )
    {
        return 0;
    }

    if ( sithMain_g_sith_mode.masterMode == SITH_MODE_OPENED )
    {
        JonesMain_ProcessMenu();

        // Added: M9.20 fixed simulation tick (ADR-0039). With engine.sim.fixedTick set, run
        // sithUpdate zero or more times from a game-time accumulator at the fixed step, then draw
        // once. Per tick the camera updates here (the draw no longer owns it) and the tick-owned
        // draw effects run (visibility marks, AI waypoint lasers, polyline updates). Menus, pause,
        // quicksave, save/load transitions, the HUD and the map stay on the rendered frame. With
        // the option off this is exactly the old single sithUpdate per frame.
        // Added: the weapon wheel runs once per rendered frame on real time, before the fixed
        // tick turns this frame's input into one queued key press.
        JonesWeaponWheelGame_UpdateFrame();
        JonesWeaponSlotsGame_UpdateFrame(); // Added: the assigned weapon slots, after the wheel state
        JonesHealthChoiceGame_UpdateFrame(); // Added: the healing item choice, after the slots

        bool bFixedTickFrame = false;
        if ( JonesFixedTick_IsEnabled() )
        {
            bFixedTickFrame = true;
            const bool bPaused  = sithTime_IsPaused() != 0;
            const int  numTicks = JonesFixedTick_BeginFrame(bPaused);
            if ( numTicks <= 0 && bPaused )
            {
                // Added: a paused rendered frame still runs the sound-mixer and control update
                // that sithUpdate does before its pause branch.
                sithUpdate();
            }

            for ( int tickNum = 0; tickNum < numTicks; ++tickNum )
            {
                sithTime_SetFrameTime(JonesFixedTick_GetStepMsec());
                JonesFixedTick_BeforeTick();
                sithUpdate();

                if ( sithCamera_g_pCurCamera )
                {
                    sithCamera_Update(sithCamera_g_pCurCamera);
                }

                sithRender_UpdateSimulationTick();
                JonesFixedTick_AfterTick();
            }
        }
        else
        {
            sithUpdate();
        }

        // Added: hide the quicksave text once one second of game time has passed since it started.
        // This replaces the Windows SetTimer message on the platforms without a window timer.
        if ( JonesMainSys_TakeQuickSaveTimerExpired() )
        {
            JonesMain_OnQuickSaveTextTimer();
        }

        // Fixed: the removed Win32 window procedure called the F5 quick save and F8 quick load
        // keys; poll them once per rendered frame, after the ticks and before the gamesave state.
        JonesQuickSave_ProcessFrame();

        // Fixed: retail ran one sithUpdate before the level-start autosave, so the save's user0 to
        // the master cog arrived after the startup cogs. The first fixed-tick frame ticks zero times,
        // and processing the save there let 07_tem's intro run user0 while startup still slept: no
        // player, SelectWeapon assert. Skip the save until a tick has advanced game time; the request
        // stays pending and runs on the next frame. The measured-clock path is untouched.
        bool bDeferGamesave = false;
        if ( bFixedTickFrame )
        {
            const char* pGamesaveFilename = NULL;
            bDeferGamesave = JonesFixedTick_ShouldDeferGamesave(
                sithGamesave_GetState(&pGamesaveFilename), sithTime_g_msecGameTime);
        }

        if ( !bDeferGamesave && JonesMain_ProcessGamesaveState() )
        {
            return -1;
        }

        // Added: make the item icons once before this gameplay frame's scene, between frames.
        JonesHudIcons_Update();

        // Note functions from ClearZBuffer to and including std3D_StartScene could be part of rdAdvanceFrame
        std3D_ClearZBuffer();
        rdCache_AdvanceFrame();

        // TODO: Refactor and enable viewport clearing in std3D instead
        if ( JonesMain_state.displaySettings.bClearBackBuffer )
        {
            stdDisplay_BackBufferFill(0, 0);
        }

        if ( !std3D_StartScene() )
        {
            // Added: M9.20. Swap every thing and the camera to the interpolated pose for this
            // drawn frame; EndDraw restores the exact post-tick values afterwards.
            JonesFixedTick_BeginDraw();

            sithDrawScene();

            // Added: dev-only --draw-trace samples the interpolated pose and the joints the scene
            // draw just built, while the blended values are still in place. Inert without a trace.
            JonesFixedTick_TraceDraw();

            sithOverlayMap_Draw();
            JonesMain_PrintQuickSave();
            JonesHud_Process();

            // below 3 function calls could be part of rdFinishFrame
            rdCache_Flush();
            rdCache_FlushAlpha();
            std3D_EndScene();

            JonesFixedTick_EndDraw();
        }

        // Added: the interaction prompt is presentation state for the present overlay, so it is
        // refreshed after the HUD and before the present in every column, even when no HUD frame
        // was drawn. The query is side-effect free.
        JonesHud_UpdateInteractionPrompt();
        JonesHudDpad_Update(); // Added: the D-pad display state, next to the interaction prompt

        JonesMain_PrintFramerate();
        stdDisplay_Update();
    }

    if ( JonesMain_bRefreshDisplayDevice && !stdDisplay_IsDeviceLost() ) // Altered: a lost graphics card can't restart
    {
        // Added: the display may change size or device, so the item icons are made again.
        JonesHudIcons_Invalidate();
        if ( !JonesDisplay_Restart(&JonesMain_state.displaySettings) )
        {
            // Success
            JonesRunLog_WriteDisplay(); // Added
            JonesMain_bRefreshDisplayDevice = false;
            return wkernel_PeekProcessEvents();
        }

        JonesDisplay_SetDefaultVideoMode(JonesMain_pDisplayEnv, &JonesMain_state.displaySettings);
        if ( !JonesDisplay_Restart(&JonesMain_state.displaySettings) )
        {
            // Success with default video mode
            JonesRunLog_WriteDisplay(); // Added
            JonesMain_bVideoModeError       = true;
            JonesMain_bRefreshDisplayDevice = false;
            return wkernel_PeekProcessEvents();
        }

        // All attempt to set video mode failed, exit game
        const char* pFormat = jonesString_GetString("JONES_STR_VIDEOERROR");
        if ( pFormat )
        {
            JonesMain_LogErrorToFile(pFormat);
        }

        JonesMain_CloseWindow(); // exits game
        return -1;
    }

    if ( JonesMain_bVideoModeError )
    {
        // Shows message box that there was an error setting video mode in previous frame and
        // was set to default video mode (640 x 480)

        char aNoDisplyError[512] = { 0 };
        const char* pErrorStr = jonesString_GetString("JONES_STR_NODISPLAY");
        if ( pErrorStr )
        {
            STD_STRCPY(aNoDisplyError, pErrorStr);
        }

        char aNoDisply2Error[512] = { 0 };
        pErrorStr = jonesString_GetString("JONES_STR_NODISPLAY2");
        if ( pErrorStr )
        {
            STD_STRCPY(aNoDisply2Error, pErrorStr);
        }

        if ( aNoDisplyError[0] && aNoDisply2Error[0] )
        {
            char aErrorText[128] = { 0 };
            STD_FORMAT(aErrorText, "%s \n %s", aNoDisplyError, aNoDisply2Error);

            tSysWindow hWnd = stdWin95_GetWindow(); // Altered: HWND -> tSysWindow, the window handle stays opaque above the platform layer
            jonesConfig_ShowMessageDialog(hWnd, "JONES_STR_DPLY_OPTS", aErrorText, 136);
        }

        JonesMain_bVideoModeError = false;
    }

    return wkernel_PeekProcessEvents();
}

// Added: the states in which Escape or Start may open the pause menu. The game is not paused
// elsewhere, the player is alive, and no cutscene, load screen or HUD menu owns the frame.
int JonesMain_CanOpenPauseMenu(void)
{
    if ( !sithPlayer_g_pLocalPlayerThing )
    {
        return 0;
    }

    const unsigned int flags = sithPlayer_g_pLocalPlayerThing->flags;
    if ( (flags & SITH_TF_DYING) != 0 || (flags & SITH_TF_DESTROYED) != 0 )
    {
        return 0;
    }

    if ( sithPlayerControls_g_bCutsceneMode || sithWorld_g_bLoading || jonesCog_g_bMenuVisible )
    {
        return 0;
    }

    if ( JonesConsole_g_bVisible || !JonesHud_IsMenuEnabled() || JonesMain_bGamePaused )
    {
        return 0;
    }

    return 1;
}
// Added: reads one gamepad button on any connected slot. The fixed mapping puts Back at 6 and
// Start at 7 (Docs/arc42/05-building-blocks/Control-And-Input.md).
static int JonesMain_ReadGamepadButton(unsigned int buttonIndex)
{
    for ( size_t joyNum = 0; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        int numPressed;
        if ( stdControl_ReadKey(STDCONTROL_JOYSTICK_GETBUTTON(joyNum, buttonIndex), &numPressed) )
        {
            return 1;
        }
    }

    return 0;
}

void JonesMain_ProcessMenu(void)
{
    int bMenuKeyPressed = 0;
    int bMenuKeyFromGamepad = 0; // Added: the device that pressed the menu key
    int bSchemeToggleBound = JonesMain_aToggleMenuKeyIds[0] != 0;
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesMain_aToggleMenuKeyIds) && JonesMain_aToggleMenuKeyIds[i]; ++i ) // Fixed: Added bounds check for i < STD_ARRAYLEN(JonesMain_aToggleMenuKeyIds)
    {
        // Fixed: skip a binding outside the key range (a joystick axis in a user scheme) instead
        // of asserting in stdControl_ReadKey.
        int numPressed;
        if ( JonesMain_aToggleMenuKeyIds[i] < STDCONTROL_MAX_KEYID
            && stdControl_ReadKey(JonesMain_aToggleMenuKeyIds[i], &numPressed) )
        {
            bMenuKeyPressed = 1;
            bMenuKeyFromGamepad = STDCONTROL_ISJOYSTICKCID(JonesMain_aToggleMenuKeyIds[i]);
            break;
        }
    }

    int numPressed;
    // The fallback belongs to the windowed run with a loaded scheme, which can omit the
    // toggle-menu action; the headless run and the Null column have no scheme and keep their old
    // bindings.
    if ( !bSchemeToggleBound && jonesConfig_HasActiveControlScheme() )
    {
        // Altered: the active control scheme binds no toggle-menu action, so keep Tab and the
        // gamepad Back button as a fallback (M7.13's stopgap).
        if ( stdControl_ReadKey(STDKEY_TAB, &numPressed) )
        {
            bMenuKeyPressed = 1;
            bMenuKeyFromGamepad = 0;
        }
        if ( JonesMain_ReadGamepadButton(6) ) // Back
        {
            bMenuKeyPressed = 1;
            bMenuKeyFromGamepad = 1;
        }
    }

    // Added: in the Modern style the gamepad's B button closes an open inventory, as its prompts
    // show. It never opens it: B is a game control (roll) while the inventory is closed.
    if ( jonesCog_g_bMenuVisible && sithControl_IsModernGamepadStyle() )
    {
        if ( JonesMain_ReadGamepadButton(1) ) // B
        {
            bMenuKeyPressed = 1;
            bMenuKeyFromGamepad = 1;
        }
    }

    int bPauseKeyPressed = stdControl_ReadKey(STDKEY_ESCAPE, &numPressed);
    bPauseKeyPressed |= JonesMain_ReadGamepadButton(7); // Start

    if ( bPauseKeyPressed && !JonesMain_bPauseMenuToggled )
    {
        if ( JonesConsole_g_bVisible )
        {
            JonesConsole_HideConsole();
        }
        else if ( JonesMain_CanOpenPauseMenu() )
        {
            JonesMain_PauseGame();
            jonesConfig_ShowPauseMenu(stdWin95_GetWindow());
            JonesMain_ResumeGame();
        }

        JonesMain_bPauseMenuToggled = true;
    }
    else if ( !bPauseKeyPressed )
    {
        JonesMain_bPauseMenuToggled = false;
    }
    if ( bMenuKeyPressed && !JonesMain_bMenuToggled && !stdControl_ReadKey(STDKEY_RCONTROL, &numPressed) && !stdControl_ReadKey(STDKEY_LCONTROL, &numPressed) )
    {
        if ( JonesConsole_g_bVisible )
        {
            JonesConsole_HideConsole();
        }
        else
        {
            JonesHud_ToggleMenuFromDevice(bMenuKeyFromGamepad != 0);
            JonesMain_bMenuToggled = true;
        }
    }
    else if ( !bMenuKeyPressed )
    {
        JonesMain_bMenuToggled = false;
    }
}

void JonesMain_PrintFramerate(void)
{
    ++JonesMain_frameCount;
    JonesMain_frameTime = stdPlatform_GetTimeMsec();

    if ( JonesMain_bPrintFramerate )
    {
        if ( JonesMain_frameTime - JonesMain_prevFrameTime > JONES_FPSPRINT_INTERVAL ) // 2 secs
        {
            JonesMain_frameRate      = (float)(JonesMain_frameCount - JonesMain_prevFrameCount) * 1000.0f / (float)(JonesMain_frameTime - JonesMain_prevFrameTime);
            JonesMain_prevFrameTime  = JonesMain_frameTime;
            JonesMain_prevFrameCount = JonesMain_frameCount;

            STD_FORMAT(
                std_g_genBuffer,
                "%02.2fHz A:%d S:%d P:%d T:%d L:%d", // Changed: Fixed typo 'Z' -> 'T'; Added: num lights
                JonesMain_frameRate,
                sithRender_g_numVisibleAdjoins,
                sithRender_g_numVisibleSectors,
                sithRender_g_numAlphaThingPoly + sithRender_g_numThingPolys + sithRender_g_numAlphaArchPolys + sithRender_g_numArchPolys,
                sithRender_g_numDrawnThings,
                sithCamera_g_pCurCamera->rdCamera.numLights // Added
            );

            JonesConsole_PrintTextWithID(JONESCONSOLE_FRAMERATEID, std_g_genBuffer);
            STDLOG_STATUS("%s\n", std_g_genBuffer);
        }
    }
}

J3DNORETURN void JonesMain_FatalErrorUnknown(void)
{
    JonesMainSys_ShowFatalMessage("Unknown error", "Unable to continue Error", true); // Altered: MessageBox moved behind the platform interface
    JonesMain_Shutdown();
    exit(1);
}

void JonesMain_TogglePrintFramerate(void)
{
    JonesMain_bPrintFramerate = JonesMain_bPrintFramerate == 0;
}

// Note: Found in debug version
//int J3DAPI JonesMain_sub_422443(SithMessage* pMsg)
//{
//    STD_ASSERTREL(pMsg);
//    if ( (sithMain_g_sith_mode.subModeFlags & SITH_SUBMODE_SYNC) != 0 )
//    {
//        JonesMain_pMessageData = *(uint8_t**)pMsg->data;
//    }
//
//    return 1;
//}

int JonesMain_Open(void)
{
    // Changed: Look for both versions of level formats (cnd and ndy). This make sure that level progress can find ndy level file 
    if ( JonesMain_EnsureLevelFileEx(JonesMain_state.aCurLevelFilename, /*bFindAll=*/true, JonesMain_state.aCurLevelFilename, STD_ARRAYLEN(JonesMain_state.aCurLevelFilename)) )
    {
        return 1;
    }

    // Open load screen
    // Note that internal state of loadscreen should be here > 1, meaning the static world has been loaded
    // so the progress bar starts at 50%
    if ( JonesMain_state.startMode == JONES_STARTMODE_LOADGAME )
    {
        JonesMain_Restore(JonesMain_aNdsFilename);
    }
    else
    {
        JonesMain_UpdateLevelNum();
        JonesDisplay_OpenLoadScreen(
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].pMatFilename,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineStart.x,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineStart.y,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineEnd.x,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineEnd.y,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].bPrimaryMusicTheme
        );
    }

    JonesDisplay_UpdateDualScreenWindowSize(&JonesMain_state.displaySettings);

    // Load savegame
    if ( strlen(JonesMain_aNdsFilename) )
    {
        int v5 = strncmp("start", JonesMain_aNdsFilename, 5u) != 0; // TODO: ??
        J3D_UNUSED(v5);

        if ( sithGamesave_Restore(JonesMain_aNdsFilename, 0) )
        {
            // Error
            const  char* pFormat = jonesString_GetString("JONES_STR_LOADERROR");
            if ( pFormat )
            {
                char aErrorText[128] = { 0 };
                STD_FORMAT(aErrorText, pFormat, JonesMain_aNdsFilename);
                JonesMain_LogErrorToFile(aErrorText);
            }

            JonesMain_CloseWindow(); // Note this will exit process
            return 1; // Added: Return 1, tho this code won't be executed as JonesMain_CloseWindow will end process
        }
        else
        {
            JonesHud_RestoreGameStatistics();
        }

        if ( JonesDisplay_Open(&JonesMain_state.displaySettings) )
        {
            return 1;
        }

        if ( JonesMain_state.startMode == JONES_STARTMODE_LOADGAME )
        {
            sithGamesave_NotifyRestored(JonesMain_aNdsFilename);
        }

        memset(JonesMain_aNdsFilename, 0, sizeof(JonesMain_aNdsFilename));
    }
    else
    {
        // Load level & open level
        if ( sithOpenNormal(JonesMain_state.aCurLevelFilename, JonesMain_state.waPlayerName) )
        {
            // Error opening level
            const  char* pFormat = jonesString_GetString("JONES_STR_OPENERROR");
            if ( pFormat )
            {
                char aErrorText[128] = { 0 };
                STD_FORMAT(aErrorText, pFormat, JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].pName);
                JonesMain_LogErrorToFile(aErrorText);
            }

            JonesMain_CloseWindow(); // Note this will exit process
            return 1; // Added: Return 1, tho this code won't be executed as JonesMain_CloseWindow will end process
        }

        if ( JonesDisplay_Open(&JonesMain_state.displaySettings) )
        {
            return 1;
        }

        sithOpenPostProcess();
    }

    JonesDisplay_CloseLoadScreen();
    return 0;
}

int J3DAPI JonesMain_EnsureLevelFile(const char* pFilename)
{
    // Changed
    return JonesMain_EnsureLevelFileEx(pFilename, /*bFindAll*/false, NULL, 0);
}

int J3DAPI JonesMain_EnsureLevelFileEx(const char* pFilename, bool bFindAll, char* pFoundFilename, size_t filenameSize)
{
    // Added overload function which searches for both cnd and ndy file in case one is not found.
    // 
    // TODO: there is an issue when loading level from different CD*.gob file than current
    //       the insert CD dialog can be shown even if file exists on disk

    char aPath[JONES_MAX_DATAPATH]; // Altered: room for long data paths (M8 wizard)
    STD_MAKEPATH(aPath, "ndy", pFilename);
    if ( JonesFile_FileExists(aPath) )
    {
        // File found
        return 0;
    }

    // Try looking for different format
    if ( bFindAll && pFoundFilename )
    {
        const char* pCurExt = stdFnames_FindExt(aPath);
        if ( pCurExt && streqi(pCurExt, "cnd") ) // Fixed: a name without extension crashed
        {
            // Fixed: Use bounded extension replacement for the fixed-size path buffer.
            stdFnames_ChangeExtEx(aPath, STD_ARRAYLEN(aPath), "ndy");
        }
        else
        {
            // Fixed: Use bounded extension replacement for the fixed-size path buffer.
            stdFnames_ChangeExtEx(aPath, STD_ARRAYLEN(aPath), "cnd");
        }

        if ( JonesFile_FileExists(aPath) )
        {
            // File found
            stdUtil_StringCopy(pFoundFilename, filenameSize, stdFnames_FindMedName(aPath));
            return 0;
        }
    }

    // No level file was found

    JonesFile_Close();

    size_t cndNum = 2 - (JonesFile_GetCurrentCDNum() != 1);
    if ( jonesConfig_ShowDialogInsertCD(stdWin95_GetWindow(), cndNum) == 1 )
    {
        return JonesFile_Open(&JonesMain_hs, JonesMain_state.aInstallPath, JonesMain_state.aCDPath);
    }

    return 1; // exit
}

int JonesMain_Close(void)
{
    JonesDisplay_Close();
    sithClose();
    return 0;
}

int J3DAPI JonesMain_Restore(const char* pNdsFilePath)
{
    if ( !pNdsFilePath )
    {
        return 1;
    }

    if ( sithGamesave_LoadLevelFilename(pNdsFilePath, JonesMain_state.aCurLevelFilename) )
    {
        return 1;
    }

    if ( JonesMain_EnsureLevelFile(JonesMain_state.aCurLevelFilename) )
    {
        return 1;
    }

    const char* pNdsFilename = strrchr(pNdsFilePath, '\\');
    if ( pNdsFilename )
    {
        ++pNdsFilename;
    }
    else
    {
        pNdsFilename = pNdsFilePath;
    }

    JonesMain_UpdateLevelNum();

    const char* pSaveName    = sithGetCurrentWorldSaveName();
    const char* pFilePrefix  = sithGetAutoSaveFilePrefix();
    char aQSaveFilename[JONESCONFIG_GAMESAVE_FILEPATHSIZE] = { 0 }; // Altered: room for user-directory paths (M8.2b)
    STD_FORMAT(aQSaveFilename, "%s%s", pFilePrefix, pSaveName);

    // Fixed: Use bounded extension replacement for the fixed-size path buffer.
    stdFnames_ChangeExtEx(aQSaveFilename, STD_ARRAYLEN(aQSaveFilename), "nds");

    // Open load screen
    if ( JonesMain_curLevelNum != 1 || streq(pNdsFilename, aQSaveFilename) )
    {
        JonesDisplay_OpenLoadScreen(
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].pMatFilename,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineStart.x,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineStart.y,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineEnd.x,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].wallineEnd.y,
            JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].bPrimaryMusicTheme
        );
    }
    else
    {
        // Note, using cyb_amap instead of cyn_amap
        JonesDisplay_OpenLoadScreen("mat\\cyb_amap", -5.0f, 187.0f, 315.0f, 297.0f, JonesMain_aCndLevelLoadInfos[1].bPrimaryMusicTheme);
    }

    return 0;
}

int JonesMain_ProcessGamesaveState(void)
{
    // Added: no save and no load once the graphics card is gone. The game ends without the player
    // having seen the state it would save.
    if ( stdDisplay_IsDeviceLost() )
    {
        return 0;
    }

    const char* pNdsFilename;
    JonesMain_curGamesaveState = sithGamesave_GetState(&pNdsFilename);

    switch ( JonesMain_curGamesaveState )
    {
        case SITHGAMESAVE_SAVE:
        {
            // Fixed: the level-start autosave runs after the first fixed tick; the master cog's
            // user0 changes simulation state when it starts the intro, and without re-capturing
            // the snapshots the next drawn frame restored the pre-intro flags and the intro hung
            // (GitHub #43). The game-over and exit dialogs also reach this inside the fixed-tick
            // draw bracket; the step ends that pose before the save and syncs after it.
            if ( JonesGamesaveStep_ProcessSave() )
            {
                // Error
                const char* pFormat = jonesString_GetString("JONES_STR_SAVEERROR");
                if ( !pFormat )
                {
                    return 1;
                }

                char aErrorText[128] = { 0 };
                STD_FORMAT(aErrorText, pFormat, pNdsFilename);
                JonesMain_LogErrorToFile(aErrorText);
                return 1;
            }

            // Success
            return 0;
        }
        case SITHGAMESAVE_RESTORE:
        {
            // Fixed: end the drawn pose before the restore (the game-over dialog loads inside the
            // fixed-tick draw bracket), so the frame's EndDraw cannot write the pre-load snapshot
            // over the loaded things afterwards.
            JonesFixedTick_EndDraw();
            if ( JonesMain_Restore(pNdsFilename) || sithGamesave_Process() )
            {
                // Error

                // Changed: Moved retrieving error string down here.
                //          Originally was at the start of the functions scope and was executed on every function call
                char aLoadLerrorStr[512] = { 0 };
                const char* pLoadErrStr = jonesString_GetString("JONES_STR_LOADERROR");
                if ( pLoadErrStr )
                {
                    STD_STRCPY(aLoadLerrorStr, pLoadErrStr);
                }

                if ( aLoadLerrorStr[0] )
                {
                    char aErrorText[128] = { 0 };
                    STD_FORMAT(aErrorText, aLoadLerrorStr, pNdsFilename);
                    JonesMain_LogErrorToFile(aErrorText);
                }

                JonesMain_CloseWindow();
                STDLOG_ERROR("Error in Restore: %s\n", pNdsFilename);
                return 1;
            }

            // Fixed: the interpolation snapshots still hold the pre-load state, and in the same
            // level the things keep their signatures, so the next drawn frame blended toward and
            // restored it (Indy put back where he was before the load; after a death the dying
            // player was restored and the game-over load looped). Re-capture both snapshots from
            // the loaded world. Not a tick.
            JonesFixedTick_SyncToSimulation();

            // Success
            JonesDisplay_CloseLoadScreen();
            return 0;
        }
    };

    return 0;
}

void JonesMain_UpdateLevelNum(void)
{
    JonesMain_curLevelNum = 0;
    for ( size_t i = 1; i < JONESLEVEL_NUMLEVELS; ++i )
    {
        if ( streqi(JonesMain_state.aCurLevelFilename, JonesMain_aCndLevelLoadInfos[i].pFilename) )
        {
            JonesMain_curLevelNum = i;
            break;
        }
    }

    if ( JonesMain_curLevelNum == 0 )
    {
        for ( size_t i = 1; i < JONESLEVEL_NUMLEVELS; ++i )
        {
            if ( streqi(JonesMain_state.aCurLevelFilename, JonesMain_aNdyLevelLoadInfos[i].pFilename) )
            {
                JonesMain_curLevelNum = i;
                return;
            }
        }
    }
}

void JonesMain_NextLevel(void)
{
    if ( !streqi(sithWorld_g_pCurrentWorld->aName, "17_PRU.cnd") )
    {
        STD_STRCPY(JonesMain_state.aCurLevelFilename, sithWorld_g_pCurrentWorld->aName);
    }
    else
    {
        const char* pPreviousLevelName = sithGamesave_GetPreviousLevelFilename();
        STD_STRCPY(JonesMain_state.aCurLevelFilename, pPreviousLevelName);
    }

    JonesMain_state.startMode = JONES_STARTMODE_STARTGAME;

    // Advance level
    JonesMain_UpdateLevelNum();
    STD_STRCPY(JonesMain_state.aCurLevelFilename, JonesMain_aCndLevelLoadInfos[++JonesMain_curLevelNum].pFilename); // Note, the JonesMain_curLevelNum gets incremented here to get the next level

    // Set process
    JonesMain_pfProcess = JonesMain_ProcessStartGame;
}

int JonesMain_ProcessStartGame(void)
{
    if ( JonesMain_Close() )
    {
        const char* pErrorStr = jonesString_GetString("JONES_STR_CLOSEERROR");
        if ( pErrorStr )
        {
            char aErrorText[128] = { 0 };
            STD_FORMAT(aErrorText, pErrorStr, JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].pName);
            JonesMain_LogErrorToFile(aErrorText);
        }

        JonesMain_CloseWindow();
    }

    if ( JonesMain_Open() )
    {
        const char* pErrorStr = jonesString_GetString("JONES_STR_OPENERROR");
        if ( pErrorStr )
        {
            char aErrorText[128] = { 0 };
            STD_FORMAT(aErrorText, pErrorStr, JonesMain_aCndLevelLoadInfos[JonesMain_curLevelNum].pName);
            JonesMain_LogErrorToFile(aErrorText);
        }

        JonesMain_CloseWindow();
    }

    JonesMain_pfProcess = JonesMain_ProcessGame;
    return 0;
}

void JonesMain_SetBonusLevel(void)
{
    JonesMain_state.startMode = JONES_STARTMODE_STARTGAME;

    sithGamesave_SetPreviousLevelFilename(JonesMain_state.aCurLevelFilename);
    STD_STRCPY(JonesMain_state.aCurLevelFilename, "17_PRU.cnd");

    JonesMain_pfProcess = JonesMain_ProcessStartGame;
}

void J3DAPI JonesMain_JumpLevel(size_t levelNum)
{
    if ( !JonesLevel_IsValidLevelNum(levelNum) )
    {
        sithConsole_PrintString("Invalid Level number!");
        return;
    }

    JonesMain_state.startMode = JONES_STARTMODE_STARTGAME;
    STD_STRCPY(JonesMain_state.aCurLevelFilename, JonesMain_aCndLevelLoadInfos[levelNum].pFilename);

    JonesMain_pfProcess = JonesMain_ProcessStartGame;
}

void JonesMain_RestartGame(void)
{
    JonesMain_curLevelNum = 1;
    STD_STRCPY(JonesMain_state.aCurLevelFilename, JonesMain_aCndLevelLoadInfos[1].pFilename);

    JonesMain_pfProcess = JonesMain_ProcessStartGame;
}

void JonesMain_RestartLevel(void)
{
    JonesMain_pfProcess = JonesMain_ProcessStartGame;
}

void JonesMain_ShowEndCredits(void)
{
    Sound_StopAllSounds(); // Added: Stop all sounds before showing end credits. Note, don't call sithSoundMixer_StopAll(), as it clears cur camera sec, which is re-assigned when sithSoundMixer_Update() is called
    JonesMain_pfProcess = JonesMain_ProcessCredits;
}

int JonesMain_ProcessCredits(void)
{
    bool bFinished = false; // Added: Init. to false

    if ( !JonesMain_bEndCredits )
    {
        JonesMain_hSndCredits = Sound_GetSoundHandle(SITHWORLD_STATICINDEX(2)); // mus_enddemo.wav
        if ( JonesMain_hSndCredits && !JonesMain_hCreditsMusic )
        {
            JonesMain_hCreditsMusic = sithSoundMixer_PlaySound(JonesMain_hSndCredits, 1.0, 0.0, SOUNDPLAY_PLAYONCE | SOUNDPLAY_LOOP);
        }

        stdControl_ReadControls();
        int numEscPressed;
        if ( !JonesMain_bEndCredits && stdControl_ReadKey(STDKEY_ESCAPE, &numEscPressed) )
        {
            JonesMain_bEndCredits = true;
        }
    }

    std3D_ClearZBuffer();
    rdCache_AdvanceFrame();
    sithSoundMixer_Update(); // Fixed: Added missing call to sithSoundMixer_Update which updates sound fadeout at the end of credits

    // TODO: Refactor and enable viewport clearing in std3D instead
    if ( JonesMain_state.displaySettings.bClearBackBuffer )
    {
        stdDisplay_BackBufferFill(0, NULL);
    }

    if ( !std3D_StartScene() )
    {
        sithDrawScene();
        if ( JonesMain_bEndCredits )
        {
            bFinished = JonesHud_DrawCredits(1, JonesMain_hCreditsMusic);
        }
        else
        {
            bFinished = JonesHud_DrawCredits(0, JonesMain_hCreditsMusic);
        }

        rdCache_Flush();
        rdCache_FlushAlpha();
        std3D_EndScene();
        stdDisplay_Update();
    }

    if ( !bFinished )
    {
        return wkernel_PeekProcessEvents();
    }

    if ( JonesMain_hCreditsMusic )
    {
        sithSoundMixer_StopSound(JonesMain_hCreditsMusic);
    }

    JonesMain_pfProcess     = JonesMain_ProcessGame;
    JonesMain_hSndCredits   = 0;
    JonesMain_hCreditsMusic = 0;
    JonesMain_bEndCredits   = false;
    JonesHud_ShowGameOverDialog(0);
    return wkernel_PeekProcessEvents();
}

int JonesMain_HasStarted(void)
{
    return JonesMain_bStartup;
}

StdDisplayEnvironment* JonesMain_GetDisplayEnvironment(void)
{
    return JonesMain_pDisplayEnv;
}

JonesDisplaySettings* JonesMain_GetDisplaySettings(void)
{
    return &JonesMain_state.displaySettings;
}

const char* JonesMain_GetDataRelease(void)
{
    return JonesMain_pDataRelease;
}

const char* JonesMain_GetInstallPath(void)
{
    return JonesMain_state.aInstallPath;
}

// Added: the level whose load-screen map the main menu shows behind its panel (ADR-0026).
const JonesLevelInfo* J3DAPI JonesMain_GetMainMenuBackgroundLevel(void)
{
    char aSavePath[JONESCONFIG_GAMESAVE_FILEPATHSIZE] = { 0 };
    stdConfig_GetString(SITHSAVEGAME_CFG_GAMEPLAY_LASTSAVEGAME, aSavePath,
        STD_ARRAYLEN(aSavePath), "");
    if ( aSavePath[0] )
    {
        char aLevelFilename[64] = { 0 };
        if ( sithGamesave_LoadLevelFilename(aSavePath, aLevelFilename) == 0 )
        {
            for ( size_t cur = JONESLEVEL_FIRSTLEVELNUM; cur < JONESLEVEL_NUMLEVELS; ++cur )
            {
                const JonesLevelInfo* pLevel = &JonesMain_aCndLevelLoadInfos[cur];
                if ( pLevel->pFilename && streqi(aLevelFilename, pLevel->pFilename) )
                {
                    return pLevel;
                }
            }
        }
    }

    return &JonesMain_aCndLevelLoadInfos[JONESLEVEL_FIRSTLEVELNUM];
}

int JonesMain_CloseWindow(void)
{
    return JonesMainSys_PostCloseMessage(); // Altered: PostMessage moved to JonesMainSys_PostCloseMessage
}

int J3DAPI JonesMain_Log(int textColor, const char* ptext)
{
    stdPlatformSys_DebugOutput(ptext); // Added
    if ( JonesMain_state.outputMode == JONES_OUTPUTMODE_CONSOLE )
    {
        stdConsole_WriteConsole(ptext, textColor);
    }

    return strlen(ptext);
}

int JonesMain_LogError(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    vsnprintf_s(std_g_genBuffer, STD_ARRAYLEN(std_g_genBuffer), STD_ARRAYLEN(std_g_genBuffer) - 1, pFormat, args);
    va_end(args); // Fixed: Add missing call to va_end

    // TODO: What's the point of using circbuf??
    char* pString = (char*)stdCircBuf_GetNextElement(&JonesMain_circBuf);
    if ( pString )
    {
        stdUtil_StringCopy(pString, 128, std_g_genBuffer);
    }

    return JonesMain_Log(JONES_LOGCONSOLE_ERRORCOLOR, std_g_genBuffer);
}

int J3DAPI JonesMain_LogWarning(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    vsnprintf_s(std_g_genBuffer, STD_ARRAYLEN(std_g_genBuffer), STD_ARRAYLEN(std_g_genBuffer) - 1, pFormat, args);
    va_end(args); // Fixed: Add missing call to va_end

    // TODO: What's the point of using circbuf??
    char* pString = (char*)stdCircBuf_GetNextElement(&JonesMain_circBuf);
    if ( pString )
    {
        stdUtil_StringCopy(pString, 128, std_g_genBuffer);
    }

    return JonesMain_Log(JONES_LOGCONSOLE_WARNINGRCOLOR, std_g_genBuffer);
}

int J3DAPI JonesMain_LogStatus(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    vsnprintf_s(std_g_genBuffer, STD_ARRAYLEN(std_g_genBuffer), STD_ARRAYLEN(std_g_genBuffer) - 1, pFormat, args);
    va_end(args); // Fixed: Add missing call to va_end

    // TODO: What's the point of using circbuf??
    char* pString = (char*)stdCircBuf_GetNextElement(&JonesMain_circBuf);
    if ( pString )
    {
        stdUtil_StringCopy(pString, 128, std_g_genBuffer);
    }

    return JonesMain_Log(JONES_LOGCONSOLE_STATUSCOLOR, std_g_genBuffer);
}

int J3DAPI JonesMain_LogDebug(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    vsnprintf_s(std_g_genBuffer, STD_ARRAYLEN(std_g_genBuffer), STD_ARRAYLEN(std_g_genBuffer) - 1, pFormat, args);
    va_end(args); // Fixed: Add missing call to va_end

    // TODO: What's the point of using circbuf??
    char* pString = (char*)stdCircBuf_GetNextElement(&JonesMain_circBuf);
    if ( pString )
    {
        stdUtil_StringCopy(pString, 128, std_g_genBuffer);
    }

    return JonesMain_Log(JONES_LOGCONSOLE_DEBUGCOLOR, std_g_genBuffer);
}

int JonesMain_NoLog(const char* pFormat, ...)
{
    J3D_UNUSED(pFormat);
    return 0;
}

void JonesMain_RefreshDisplayDevice(void)
{
    JonesMain_bRefreshDisplayDevice = true;
}

int JonesMain_PlayIntroMovie(void)
{
    JonesMainSys_UseIntroWindowProc(); // Altered: window proc setting moved to JonesMainSys_UseIntroWindowProc
    JonesMain_bNoProcessWndEvents = 0;

    int result = wkernel_PeekProcessEvents();
    if ( result )
    {
        return result;
    }

    tDirectSound* pDSound = SoundDriver_GetDSound();
    tSysWindow hwnd = stdWin95_GetWindow(); // Altered: HWND -> tSysWindow, the window handle stays opaque above the platform layer
    SmushPlay_SysStartup(hwnd, pDSound);
    SmushPlay_SetGlobalVolume((size_t)(JonesMain_state.soundSettings.maxSoundVolume * 127.0f));

    StdVideoMode videoMode;
    if ( stdDisplay_GetCurrentVideoMode(&videoMode) )
    {
        return result;
    }

    // Set video filename base on screen resolution
    // Altered: always the full-size intro movie; the smaller one was tied to the removed performance
    // level (ADR-0048).
    const char aJonesopn_640x480[16] = "jonesopn.snm";
    const char aJonesopn_512x384[16] = "jonesopn_5.snm";
    const char aJonesopn_800x600[16] = "jonesopn_8.snm";

    char aFilename[256] = { 0 };
    if ( videoMode.rasterInfo.width == 512 )
    {
        STD_STRCPY(aFilename, aJonesopn_512x384);
    }
    else if ( videoMode.rasterInfo.width != 640 )
    {
        STD_STRCPY(aFilename, aJonesopn_800x600); // Changed: Changed to use aJonesopn_800x600 by default, was aJonesopn_640x480
    }
    else // 640 x 480
    {
        STD_STRCPY(aFilename, aJonesopn_640x480);
    }

    char aPath[JONES_MAX_DATAPATH] = { 0 }; // Altered: room for long data paths (M8 wizard)
    if ( stdFileUtil_FileExists(aFilename) )
    {
        STD_STRCPY(aPath, aFilename);
    }
    else
    {
        // Added: Check if video exists in full resource path
        STD_MAKEPATH(aPath, JonesFile_GetResourcePath(), aFilename);
        if ( !stdFileUtil_FileExists(aPath) )
        {
            // Fallback to CD
            char aResDir[JONES_MAX_DATAPATH]; // Altered: room for long data paths (M8 wizard)
            stdConfig_GetString(JONESCONFIG_CFG_SOURCEPATH, aPath, STD_ARRAYLEN(aPath), "");
            STD_FORMAT(aResDir, "%sresource", aPath);
            STD_MAKEPATH(aPath, aResDir, aFilename);

            if ( !stdFileUtil_FileExists(aPath) )
            {
                // Failed to locate game videos, return
                JonesMainSys_UseGameWindowProc(); // Altered: window proc setting moved to JonesMainSys_UseGameWindowProc
                return wkernel_PeekProcessEvents();
            }
        }
    }

    stdPlatform_Sleep(100u);

    if ( memcmp(&stdColor_cfRGB555, &videoMode.rasterInfo.colorInfo, 44) == 0 )
    {
        JonesMain_introVideoMode = 2;
        JonesMain_aIntroMovieColorTable = (uint8_t*)STDMALLOC(((int)UINT16_MAX + 1) * sizeof(int16_t));
        if ( JonesMain_aIntroMovieColorTable )
        {
            // Init pixel conversion table
            for ( uint32_t pixel = 0; pixel < (uint32_t)UINT16_MAX + 1; ++pixel )
            {
                ((uint16_t*)JonesMain_aIntroMovieColorTable)[pixel] = stdDisplay_EncodeFromRGB565((uint16_t)pixel);
            }

            // Play intro movie
            SmushPlay_PlayMovie(aPath, 15, 0, 0, 0, 640, 480, -1, 0, JonesMain_IntroMovieBlt555, 1, 1000000, 1000000);

            if ( JonesMain_aIntroMovieColorTable )
            {
                stdMemory_Free(JonesMain_aIntroMovieColorTable);
            }

            JonesMain_aIntroMovieColorTable = NULL;
        }
    }
    else if ( memcmp(&stdColor_cfRGB565, &videoMode.rasterInfo.colorInfo, 44) == 0 )
    {
        // Play intro movie
        JonesMain_introVideoMode = 1;
        SmushPlay_PlayMovie(aPath, 15, 0, 0, 0, 640, 480, -1, 0, JonesMain_IntroMovieBlt565, 1, 1000000, 1000000);
    }
    else if ( memcmp(&stdColor_cfBGR888, &videoMode.rasterInfo.colorInfo, 44) == 0 || memcmp(&stdColor_cfRGB888, &videoMode.rasterInfo.colorInfo, 44) == 0 )
    {
        JonesMain_introVideoMode = 3;
    }
    else if ( memcmp(&stdColor_cfBGR8888, &videoMode.rasterInfo.colorInfo, 44) == 0 || memcmp(&stdColor_cfRGB8888, &videoMode.rasterInfo.colorInfo, 44) == 0 )
    {
        JonesMain_introVideoMode = 4;
        JonesMain_aIntroMovieColorTable = (uint8_t*)STDMALLOC(((int)UINT16_MAX + 1) * sizeof(uint32_t));
        if ( JonesMain_aIntroMovieColorTable )
        {
            // Init pixel conversion table
            for ( uint32_t pixel = 0; pixel < (uint32_t)UINT16_MAX + 1; ++pixel )
            {
                ((uint32_t*)JonesMain_aIntroMovieColorTable)[pixel] = stdDisplay_EncodeFromRGB565((uint16_t)pixel);
            }

            // Play intro movie
            SmushPlay_PlayMovie(aPath, 15, 0, 0, 0, 640, 480, -1, 0, JonesMain_IntroMovieBlt32, 1, 1000000, 1000000);

            if ( JonesMain_aIntroMovieColorTable )
            {
                stdMemory_Free(JonesMain_aIntroMovieColorTable);
            }

            JonesMain_aIntroMovieColorTable = NULL;
        }
    }
    else
    {
        JonesMain_introVideoMode = 0;
    }

    SmushPlay_SysShutdown();
    JonesMain_bSkipIntro = false;

    // Set window process to game process
    JonesMainSys_UseGameWindowProc(); // Altered: window proc setting moved to JonesMainSys_UseGameWindowProc

    if ( JonesMain_bNoProcessWndEvents == 1 )
    {
        return 1;
    }

    return wkernel_PeekProcessEvents();
}

void JonesMain_OnSkipIntro(void)
{
    JonesMain_bSkipIntro = true;
}

// Added: fit a movie bitmap into the canvas at its own aspect, centered. A wider canvas leaves
// black pillars at the sides and a taller one black bars at the top and bottom; matching aspects
// still fill the canvas, as the original blit did at 4:3.
void J3DAPI JonesMain_GetMovieDestination(uint32_t bitmapWidth, uint32_t bitmapHeight,
    uint32_t screenWidth, uint32_t screenHeight, int* pX, int* pY, int* pWidth, int* pHeight)
{
    uint32_t destWidth  = screenWidth;
    uint32_t destHeight = screenHeight;

    if ( bitmapWidth != 0 && bitmapHeight != 0 && screenWidth != 0 && screenHeight != 0 )
    {
        uint64_t scaledWidth  = (uint64_t)screenHeight * bitmapWidth;
        uint64_t scaledHeight = (uint64_t)screenWidth * bitmapHeight;
        if ( scaledHeight > scaledWidth )
        {
            // Wider canvas: keep the full height and pillarbox.
            destWidth = (uint32_t)(scaledWidth / bitmapHeight);
        }
        else
        {
            // Taller canvas: keep the full width and letterbox.
            destHeight = (uint32_t)(scaledHeight / bitmapWidth);
        }
    }

    *pX      = (int)((screenWidth - destWidth) / 2u);
    *pY      = (int)((screenHeight - destHeight) / 2u);
    *pWidth  = (int)destWidth;
    *pHeight = (int)destHeight;
}

// Added: the movie blits only overwrite their destination rectangle, so clear the canvas first
// and let the surrounding pillars or bars show as black instead of the previous frame's pixels.
static void JonesMain_ClearMovieBars(void* pSurface, uint32_t width, uint32_t height, int pitch, size_t bytesPerPixel)
{
    for ( uint32_t y = 0; y < height; ++y )
    {
        memset((uint8_t*)pSurface + (size_t)pitch * y, 0, (size_t)width * bytesPerPixel);
    }
}

int J3DAPI JonesMain_IntroMovieBlt565(const SmushBitmap* pBitmap, int a2)
{
    J3D_UNUSED(a2);

    uint32_t i;
    uint32_t j;
    size_t curHeight;
    size_t curWidth;
    uint8_t* pPixels;
    uint32_t height;
    uint32_t width;
    void* pSurface;
    uint8_t* pCurPixelIn;
    uint16_t* pCurPixelOut;
    uint8_t* pRow;
    int pitch;
    int destX;
    int destY;
    int destWidth;
    int destHeight;

    // Fixed: a refused lock leaves pSurface unset, which happens when the graphics card is lost here.
    if ( stdDisplay_LockBackBuffer(&pSurface, &width, &height, &pitch) )
    {
        return 1; // ends the movie
    }

    JonesMain_GetMovieDestination(pBitmap->width, pBitmap->height, width, height,
        &destX, &destY, &destWidth, &destHeight);
    JonesMain_ClearMovieBars(pSurface, width, height, pitch, sizeof(uint16_t));

    pRow = (uint8_t*)pSurface + (size_t)destY * pitch;
    pPixels = (uint8_t*)pBitmap->pPixels;
    curHeight = 0;

    for ( i = 0; i < (uint32_t)destHeight; ++i )
    {
        curWidth = 0;
        pCurPixelIn = pPixels;
        pCurPixelOut = (uint16_t*)(pRow + (size_t)destX * sizeof(uint16_t));

        for ( j = 0; j < (uint32_t)destWidth; ++j )
        {
            *pCurPixelOut++ = *(uint16_t*)pCurPixelIn;

            curWidth += pBitmap->width;
            while ( (int)curWidth >= destWidth )
            {
                curWidth -= destWidth;
                pCurPixelIn += pBitmap->pixelSize;
            }
        }

        pRow += pitch;

        curHeight += pBitmap->height;
        while ( (int)curHeight >= destHeight )
        {
            curHeight -= destHeight;
            pPixels += pBitmap->pitch;
        }
    }

    stdDisplay_UnlockBackBuffer();

    stdDisplay_Update();

    if ( !JonesMain_bSkipIntro )
    {
        if ( !wkernel_PeekProcessEvents() )
        {
            return 0;
        }

        JonesMain_bNoProcessWndEvents = 1;
    }

    if ( JonesMain_aIntroMovieColorTable )
    {
        stdMemory_Free(JonesMain_aIntroMovieColorTable);
    }

    JonesMain_aIntroMovieColorTable = 0;
    return 1;
}

int J3DAPI JonesMain_IntroMovieBlt555(const SmushBitmap* pBitmap, int a2)
{
    J3D_UNUSED(a2);

    uint32_t i;
    uint32_t j;
    size_t curHeight;
    size_t curWidth;
    uint8_t* pPixels;
    uint32_t height;
    uint32_t width;
    void* pSurface;
    uint8_t* pCurPixelIn;
    uint16_t* pCurPixelOut;
    uint8_t* pRow;
    int pitch;
    int destX;
    int destY;
    int destWidth;
    int destHeight;

    // Fixed: a refused lock leaves pSurface unset, which happens when the graphics card is lost here.
    if ( stdDisplay_LockBackBuffer(&pSurface, &width, &height, &pitch) )
    {
        return 1; // ends the movie
    }

    JonesMain_GetMovieDestination(pBitmap->width, pBitmap->height, width, height,
        &destX, &destY, &destWidth, &destHeight);
    JonesMain_ClearMovieBars(pSurface, width, height, pitch, sizeof(uint16_t));

    pRow = (uint8_t*)pSurface + (size_t)destY * pitch;
    pPixels = (uint8_t*)pBitmap->pPixels;
    curHeight = 0;

    for ( i = 0; i < (uint32_t)destHeight; ++i )
    {
        curWidth = 0;
        pCurPixelIn = pPixels;
        pCurPixelOut = (uint16_t*)(pRow + (size_t)destX * sizeof(uint16_t));

        for ( j = 0; j < (uint32_t)destWidth; ++j )
        {
            *pCurPixelOut++ = *(uint16_t*)&JonesMain_aIntroMovieColorTable[2 * *(uint16_t*)pCurPixelIn];

            curWidth += pBitmap->width;
            while ( (int)curWidth >= destWidth )
            {
                curWidth -= destWidth;
                pCurPixelIn += pBitmap->pixelSize;
            }
        }

        pRow += pitch;

        curHeight += pBitmap->height;
        while ( (int)curHeight >= destHeight )
        {
            curHeight -= destHeight;
            pPixels += pBitmap->pitch;
        }
    }

    stdDisplay_UnlockBackBuffer();

    stdDisplay_Update();

    if ( !JonesMain_bSkipIntro )
    {
        if ( !wkernel_PeekProcessEvents() )
        {
            return 0;
        }

        JonesMain_bNoProcessWndEvents = 1;
    }

    if ( JonesMain_aIntroMovieColorTable )
    {
        stdMemory_Free(JonesMain_aIntroMovieColorTable);
    }

    JonesMain_aIntroMovieColorTable = 0;
    return 1;
}

int J3DAPI JonesMain_IntroMovieBlt32(const SmushBitmap* pBitmap, int a2)
{
    J3D_UNUSED(a2);

    uint32_t i;
    uint32_t j;
    size_t curHeight;
    size_t curWidth;
    uint8_t* pPixels;
    uint32_t height;
    uint32_t width;
    void* pSurface;
    uint8_t* pCurPixelIn;
    uint32_t* pCurPixelOut;
    uint8_t* pRow;
    int pitch;
    int destX;
    int destY;
    int destWidth;
    int destHeight;

    // Fixed: a refused lock leaves pSurface unset, which happens when the graphics card is lost here.
    if ( stdDisplay_LockBackBuffer(&pSurface, &width, &height, &pitch) )
    {
        return 1; // ends the movie
    }

    JonesMain_GetMovieDestination(pBitmap->width, pBitmap->height, width, height,
        &destX, &destY, &destWidth, &destHeight);
    JonesMain_ClearMovieBars(pSurface, width, height, pitch, sizeof(uint32_t));

    pRow = (uint8_t*)pSurface + (size_t)destY * pitch;
    pPixels = (uint8_t*)pBitmap->pPixels;
    curHeight = 0;

    for ( i = 0; i < (uint32_t)destHeight; ++i )
    {
        curWidth = 0;
        pCurPixelIn = pPixels;
        pCurPixelOut = (uint32_t*)(pRow + (size_t)destX * sizeof(uint32_t));

        for ( j = 0; j < (uint32_t)destWidth; ++j )
        {
            *pCurPixelOut++ = *(uint32_t*)&JonesMain_aIntroMovieColorTable[4 * *(uint16_t*)pCurPixelIn];

            curWidth += pBitmap->width;
            while ( (int)curWidth >= destWidth )
            {
                curWidth -= destWidth;
                pCurPixelIn += pBitmap->pixelSize;
            }
        }

        pRow += pitch;

        curHeight += pBitmap->height;
        while ( (int)curHeight >= destHeight )
        {
            curHeight -= destHeight;
            pPixels += pBitmap->pitch;
        }
    }

    stdDisplay_UnlockBackBuffer();

    stdDisplay_Update();

    if ( !JonesMain_bSkipIntro )
    {
        if ( !wkernel_PeekProcessEvents() )
        {
            return 0;
        }

        JonesMain_bNoProcessWndEvents = 1;
    }

    if ( JonesMain_aIntroMovieColorTable )
    {
        stdMemory_Free(JonesMain_aIntroMovieColorTable);
    }

    JonesMain_aIntroMovieColorTable = NULL;
    return 1;
}

J3DNORETURN void J3DAPI JonesMain_Assert(const char* pErrorText, const char* pSrcFile, int line)
{
    if ( JonesMain_bAssertTriggered )
    {
        stdPlatformSys_DebugBreak(); // Altered: DebugBreak moved behind the platform interface
        exit(1);
    }
    JonesMain_bAssertTriggered = true;

    size_t filenamePos   = 0;
    bool bFoundFilename = false;
    for ( size_t i = 0; pSrcFile[i]; ++i )
    {
        if ( pSrcFile[i] == '\\' )
        {
            bFoundFilename = true;
            filenamePos    = i;
        }
    }

    if ( bFoundFilename )
    {
        ++filenamePos;
    }

    // Altered: Use local buffer instead of global buffer
    char aErrorText[1024] = { 0 };
    STD_FORMAT(aErrorText, "%s(%d):  %s\n", &pSrcFile[filenamePos], line, pErrorText);
    std_g_pHS->pErrorPrint("ASSERT: %s", aErrorText);

    // Added: Log callstack backtrace
    stdPlatform_PrintStackTrace((tStackTracePrintFunc)std_g_pHS->pErrorPrint, /*numFrames=*/64); // Altered: Cast the variadic print function to the matching signature

    JonesMainSys_ShowFatalMessage(aErrorText, "Assert Handler", false); // Altered: MessageBox moved behind the platform interface

    stdPlatformSys_DebugBreak(); // Altered: DebugBreak moved behind the platform interface
    JonesMain_Shutdown();
    exit(1);
}

size_t J3DAPI JonesMain_GetToggleMenuControlKeys(size_t* pOutKeys, size_t maxKeys)
{
    // Added: the active scheme's toggle-menu keys, for the Controls screen and the menu fallback.
    if ( !pOutKeys || !maxKeys )
    {
        return 0;
    }

    size_t count = 0;
    while ( count < STD_ARRAYLEN(JonesMain_aToggleMenuKeyIds)
        && count < maxKeys
        && JonesMain_aToggleMenuKeyIds[count] )
    {
        pOutKeys[count] = JonesMain_aToggleMenuKeyIds[count];
        ++count;
    }

    return count;
}

void J3DAPI JonesMain_BindToggleMenuControlKeys(const size_t* paKeyIds, size_t numKeys)
{
    // Added
    STD_ASSERT(paKeyIds);

    memset(JonesMain_aToggleMenuKeyIds, 0, sizeof(JonesMain_aToggleMenuKeyIds)); // Fixed: Fixed size
    for ( size_t i = 0; i < J3DMIN(numKeys, STD_ARRAYLEN(JonesMain_aToggleMenuKeyIds)); ++i ) // Added: Add clamp to array size
    {
        JonesMain_aToggleMenuKeyIds[i] = paKeyIds[i];
    }
}

void JonesMain_InitializeHUD(void)
{
    JonesHud_EnableMenu(0);
    JonesHud_SetHealthBarAlpha(0.0f);
    jonesCog_g_bShowHealthHUD  = 0;
    jonesCog_g_bEnableGamesave = 1;
}

int J3DAPI JonesMain_SaveHUD(DPID idTo, unsigned int outstream)
{
    SITHDSS_STARTOUT(SITHDSS_HUDSTATE);
    SITHDSS_PUSHUINT8(JonesHud_IsMenuEnabled());
    SITHDSS_PUSHUINT8(jonesCog_g_bShowHealthHUD);
    SITHDSS_PUSHFLOAT(JonesHud_GetHealthBarAlpha());
    SITHDSS_ENDOUT;
    STD_ASSERT(sithMulti_g_message.length == 6);

    //sithMulti_g_message.data[0] = JonesHud_IsMenuEnabled();
    //sithMulti_g_message.data[1] = jonesCog_g_bShowHealthHUD;
    //*(float*)&sithMulti_g_message.data[2] = JonesHud_GetHealthBarAlpha();
    //sithMulti_g_message.type = 47;
    //sithMulti_g_message.length = 6;

    return sithMessage_SendMessage(&sithMulti_g_message, idTo, outstream, 0x01);
}

int J3DAPI JonesMain_RestoreHUD(const SithMessage* pMsg)
{
    STD_ASSERTREL(pMsg);
    SITHDSS_STARTIN(pMsg);

    JonesHud_EnableMenu(SITHDSS_POPUINT8());
    jonesCog_g_bShowHealthHUD = SITHDSS_POPUINT8();
    JonesHud_SetHealthBarAlpha(SITHDSS_POPFLOAT());
    SITHDSS_ENDIN;

    /*  JonesHud_EnableMenu(pMsg->data[0]);
      jonesCog_g_bShowHealthHUD = pMsg->data[1];
      JonesHud_SetHealthBarAlpha(*(float*)&pMsg->data[2]);*/
    return 1;
}

size_t JonesMain_GetCurrentLevelNum(void)
{
    return JonesMain_curLevelNum;
}

size_t JonesMain_GetFrameCount(void)
{
    // Added: Read-only view of the engine's frame counter for the headless Null runner;
    // it only advances in JonesMain_ProcessGame through JonesMain_PrintFramerate.
    return JonesMain_frameCount;
}

void J3DAPI JonesMain_LogErrorToFile(const char* pErrorText)
{
    // Fixed: cache pErrorText, this prevents accidental override of pErrorText when it's cached in jonesString_GetString
    char* pErrorStr = (char*)stdCircBuf_GetNextElement(&JonesMain_circBuf);
    if ( pErrorStr )
    {
        stdUtil_StringCopy(pErrorStr, 128, pErrorText);
        pErrorText = pErrorStr;
    }

    stdRunLog_Write(STDRUNLOG_ERROR, pErrorText); // Added

    char aFilePath[STDUSERDIR_MAXPATH] = { 0 };
    const char* pFilename = jonesString_GetString("JONES_STR_ERRORFILE");
    if ( !pFilename )
    {
        pFilename = "JonesError.txt";
    }

    if ( stdUserDir_GetPath()[0] != '\0' )
    {
        // Added: the error file is user output and lives in the user directory (ADR-0019).
        if ( !stdUserDir_MakePath(aFilePath, sizeof(aFilePath), pFilename) )
        {
            aFilePath[0] = '\0';
        }
    }

    if ( aFilePath[0] == '\0' && pFilename )
    {
        // Changed: Use cwd path instead of install path from registry.
        //          This subsequently fixes also fatal error where there was registry startup error 
        //          and accidentally trying to access shutdown registry system here to retrieve install path, which would result in assert.
        const char* pCwdPath = JonesFile_GetWorkingDirPath();
        size_t pathLen = strlen(pCwdPath);
        if ( pathLen )
        {
            if ( pCwdPath[pathLen - 1] == '\\' ) // Fixed: before: aFilePath[pathLen + 127] == '\\'
            {
                STD_FORMAT(aFilePath, "%s%s", pCwdPath, pFilename);
            }
            else
            {
                STD_FORMAT(aFilePath, "%s\\%s", pCwdPath, pFilename);
            }
        }
        else
        {
            STD_FORMAT(aFilePath, ".\\\\%s", pFilename);
        }
    }

    if ( pErrorText && strlen(pErrorText) )
    {
        FILE* fp = NULL;
        if ( fopen_s(&fp, aFilePath, "wt+") == 0 && fp )
        {
            fprintf(fp, "%s", pErrorText); // Fixed: the text isn't a format string
            fprintf(fp, "\n");
            fclose(fp);
        }
    }
}

void J3DAPI JonesMain_LoadSettings(StdDisplayEnvironment* pDisplayEnv, JonesState* pConfig)
{
    // Set local player name to computer name
    size_t nSize    = STD_ARRAYLEN(pConfig->waPlayerName);
    char aText[128] = { 0 }; // Added: Init to 0
    if ( JonesMainSys_GetComputerName(aText, nSize) ) // Altered: GetComputerName moved to JonesMainSys_GetComputerName
    {
        STD_TOWSTR(pConfig->waPlayerName, aText);
    }
    else
    {
        STD_TOWSTR(pConfig->waPlayerName, "NoName");
    }

    // Removed: rdModel3K module not supported 
    //if ( stdConfig_GetIntEx("graphics.katmai", 1) && rdModel3K_sub_4E2ED0() )
    //{
    //    rdModel3K_sub_4E2F00(1);
    //    rdModel3K_sub_4E1DA0();
    //    rdModel3K_sub_4E2F00(0);
    //}

    // Make sure sith has all required dirs set
    sithMakeDirs();

    stdConfig_GetString(JONESCONFIG_CFG_GAMEPLAY_STARTLEVEL, pConfig->aCurLevelFilename, STD_ARRAYLEN(pConfig->aCurLevelFilename), "");

    pConfig->displaySettings.bWindowMode  = stdConfig_GetBool(JONESDISPLAY_CFG_GRAPHICS_WINDOW, false);
    pConfig->displaySettings.bDualMonitor = stdConfig_GetBool(JONESDISPLAY_CFG_GRAPHICS_DUALMONITOR, false);
    pConfig->displaySettings.bBuffering   = stdConfig_GetBool(JONESDISPLAY_CFG_GRAPHICS_BUFFERING, false);
    pConfig->displaySettings.filter       = stdConfig_GetInt(JONESDISPLAY_CFG_GRAPHICS_MIPMAPFILTER, STD3D_MIPMAPFILTER_TRILINEAR); // Altered: Set trilinear as default (OG bilinear)

    pConfig->displaySettings.bFog       = stdConfig_GetBool(JONESDISPLAY_CFG_ENGINE_RENDER_FOGENABLED, true);
    pConfig->displaySettings.fogDensity = stdConfig_GetFloat(JONESDISPLAY_CFG_ENGINE_RENDER_FOGDENSITY, 1.0f);
    std3D_EnableFog(pConfig->displaySettings.bFog, pConfig->displaySettings.fogDensity);

    sithRender_g_fogDensity = pConfig->displaySettings.fogDensity * 100.0f;

    pConfig->bDevMode  = stdConfig_GetBool(JONESCONFIG_CFG_DEVMODE, false);
    // Added: the windowed Babylon build has no launcher and no developer dialog, so a missing
    // startMode or 2 opens the main menu; the other columns keep their values (ADR-0026).
    const int bHasStartMode = stdConfig_Contains(JONESCONFIG_CFG_STARTMODE);
    pConfig->startMode = stdConfig_GetInt(JONESCONFIG_CFG_STARTMODE, JONES_STARTMODE_DEVELOPERDIALOG);
    pConfig->startMode = jonesConfig_ResolveStartMode(pConfig->startMode, bHasStartMode);
    pConfig->startMode = STDMATH_CLAMP(pConfig->startMode, JONES_STARTMODE_STARTGAME, JONES_STARTMODE_MAINMENU);

    pConfig->outputMode = stdConfig_GetInt(JONESCONFIG_CFG_LOG_MODE, JONES_OUTPUTMODE_NONE);
    pConfig->logLevel   = stdConfig_GetInt(JONESCONFIG_CFG_LOG_LEVEL, JONES_LOGLEVEL_NORMAL);

    pConfig->displaySettings.geoMode   = stdConfig_GetInt(JONESDISPLAY_CFG_ENGINE_RENDER_GEOMETRYMODE, RD_GEOMETRY_FULL);
    pConfig->displaySettings.lightMode = stdConfig_GetInt(JONESDISPLAY_CFG_ENGINE_RENDER_LIGHTINGMODE, RD_LIGHTING_GOURAUD);

    // Altered: off by default again, as in the original; the high-poly Indy model opens gaps at the elbows
    // during the backward step. Options > Display turns it on.
    int bHiPoly = stdConfig_GetBool(JONESDISPLAY_CFG_ENGINE_RENDER_HIPOLY, false);
    sithModel_EnableHiPoly(bHiPoly); // Added

    // Added: the player's Field of view option. 0 or a missing key keeps the original default,
    // so a run with no option behaves exactly as before.
    sithCamera_SetGameplayFOV(stdConfig_GetFloat(JONESDISPLAY_CFG_ENGINE_RENDER_FOV, 0.0f));

    JonesMain_pStartupDisplayEnv = pDisplayEnv;

    stdConfig_GetString(JONESDISPLAY_CFG_GRAPHICS_DISPLAY, aText, STD_ARRAYLEN(aText), "");

    // Altered: Changed to use first found HAL display if no display is found
    int halDisplayIdx = -1;
    bool bFoundDisplay = false;
    for ( size_t i = 0; i < JonesMain_pStartupDisplayEnv->numInfos; ++i )
    {
        if ( halDisplayIdx == -1 && JonesMain_pStartupDisplayEnv->aDisplayInfos[i].displayDevice.bHAL )
        {
            halDisplayIdx = i;
        }

        if ( streq(JonesMain_pStartupDisplayEnv->aDisplayInfos[i].displayDevice.aDriverName, aText) )
        {
            pConfig->displaySettings.displayDeviceNum = i;
            bFoundDisplay = true;
            break;
        }
    }

    if ( !bFoundDisplay && halDisplayIdx != -1 )
    {
        pConfig->displaySettings.displayDeviceNum = halDisplayIdx;
    }

    StdDisplayInfo* pDisplay = &JonesMain_pStartupDisplayEnv->aDisplayInfos[pConfig->displaySettings.displayDeviceNum];
    for ( size_t i = 0; i < pDisplay->numDevices; ++i )
    {
        if ( strstr(pDisplay->aDevices[i].deviceDescription, "HAL") ) // contains "HAL" word
        {
            pConfig->displaySettings.device3DNum = i;
            break;
        }
    }

    stdConfig_GetString(JONESDISPLAY_CFG_GRAPHICS_DEVICE, aText, STD_ARRAYLEN(aText), "");
    for ( size_t i = 0; i < pDisplay->numDevices; ++i )
    {
        if ( streq(pDisplay->aDevices[i].deviceDescription, aText) )
        {
            pConfig->displaySettings.device3DNum = i;
            break;
        }
    }

    // Added: a first start has no resolution keys. The desktop mode fills only the missing ones,
    // so an existing Jones.cfg always wins; the headless/Null column keeps 640x480.
    const int bHasWidth  = stdConfig_Contains(JONESDISPLAY_CFG_GRAPHICS_WIDTH);
    const int bHasHeight = stdConfig_Contains(JONESDISPLAY_CFG_GRAPHICS_HEIGHT);
    const int configWidth  = bHasWidth ? stdConfig_GetInt(JONESDISPLAY_CFG_GRAPHICS_WIDTH, 640) : 0;
    const int configHeight = bHasHeight ? stdConfig_GetInt(JONESDISPLAY_CFG_GRAPHICS_HEIGHT, 480) : 0;

    StdVideoMode desktopMode;
    StdVideoMode* pDesktopMode = stdDisplay_GetDesktopMode(&desktopMode) == 0 ? &desktopMode : NULL;

    int firstRunWidth  = 640;
    int firstRunHeight = 480;
    JonesDisplay_ResolveFirstRunMode(pDesktopMode, bHasWidth, configWidth, bHasHeight,
        configHeight, &firstRunWidth, &firstRunHeight);

    if ( !bHasWidth )
    {
        stdConfig_SetInt(JONESDISPLAY_CFG_GRAPHICS_WIDTH, firstRunWidth);
    }
    if ( !bHasHeight )
    {
        stdConfig_SetInt(JONESDISPLAY_CFG_GRAPHICS_HEIGHT, firstRunHeight);
    }

    JonesMain_curVideoMode.aspectRatio                    = 1.0f;
    JonesMain_curVideoMode.rasterInfo.width               = (uint32_t)firstRunWidth;
    JonesMain_curVideoMode.rasterInfo.height              = (uint32_t)firstRunHeight;
    JonesMain_curVideoMode.rasterInfo.colorInfo.bpp       = stdConfig_GetInt(JONESDISPLAY_CFG_GRAPHICS_BPP, 32);          // Altered: Changed 16 bpp to 32
    JonesMain_curVideoMode.refreshRate                    = stdConfig_GetInt(JONESDISPLAY_CFG_GRAPHICS_REFRESHRATE, 60); // Added
    JonesMain_curVideoMode.rasterInfo.colorInfo.colorMode = STDCOLOR_RGB;

    pConfig->displaySettings.videoModeNum = JonesMain_FindClosestVideoMode(JonesMain_pStartupDisplayEnv, &JonesMain_curVideoMode, pConfig->displaySettings.displayDeviceNum);
    JonesMain_curVideoMode = pDisplay->aModes[pConfig->displaySettings.videoModeNum];

    pConfig->displaySettings.width  = JonesMain_curVideoMode.rasterInfo.width;
    pConfig->displaySettings.height = JonesMain_curVideoMode.rasterInfo.height;
    pConfig->displaySettings.bClearBackBuffer = 0;

    pConfig->soundSettings.b3DHWSupport  = stdConfig_GetBool(JONESCONFIG_CFG_SOUND_HW, false);
    pConfig->soundSettings.bReverseSound = stdConfig_GetBool(JONESCONFIG_CFG_SOUND_REVERSE, false);

    // Added: the output device is presentation only, in both profiles. Read with the other sound
    // settings; the driver keeps the id and opens it when sound opens.
    char aOutputDevice[SOUNDDRIVER_OUTPUTDEVICE_ID_MAX + 1] = { 0 };
    stdConfig_GetString(JONESCONFIG_CFG_ENGINE_AUDIO_OUTPUTDEVICE, aOutputDevice, STD_ARRAYLEN(aOutputDevice), "");
    if ( !stdConfig_Contains(JONESCONFIG_CFG_ENGINE_AUDIO_OUTPUTDEVICE) )
    {
        stdConfig_SetString(JONESCONFIG_CFG_ENGINE_AUDIO_OUTPUTDEVICE, aOutputDevice);
    }

    SoundDriver_SetConfiguredOutputDevice(aOutputDevice);
}

// Added: Startup display environment read by the dev dialog in the platform layer
StdDisplayEnvironment* JonesMain_GetStartupDisplayEnv(void)
{
    return JonesMain_pStartupDisplayEnv;
}

// Added: Startup video mode read by the dev dialog in the platform layer
StdVideoMode* JonesMain_GetCurVideoMode(void)
{
    return &JonesMain_curVideoMode;
}

size_t J3DAPI JonesMain_FindClosestVideoMode(const StdDisplayEnvironment* pList, const StdVideoMode* pVideoMode, size_t deviceNum)
{
    size_t   otherSizeAnyRateMode      = 0; // last matching-bpp mode; 0 when no mode has the requested bit depth
    size_t   otherSizeMatchRateMode    = 0;
    bool     bOtherSizeMatchRateFound  = false;
    size_t   sameSizeOtherRateMode     = 0;
    uint32_t sameSizeOtherRateDistance = 0;
    bool     bSameSizeOtherRateFound   = false;

    StdDisplayInfo* pDisplay = &pList->aDisplayInfos[deviceNum];
    for ( size_t i = 0; i < pList->aDisplayInfos[deviceNum].numModes; ++i )
    {
        if ( pDisplay->aModes[i].rasterInfo.colorInfo.bpp == pVideoMode->rasterInfo.colorInfo.bpp ) // Fixed: Changed hardcoded 16 BPP check to pVideoMode BPP compare
        {
            const bool bRateMatches = pDisplay->aModes[i].refreshRate == 0 || pDisplay->aModes[i].refreshRate == pVideoMode->refreshRate; // Added: Add refresh rate check

            otherSizeAnyRateMode = i;

            if ( bRateMatches )
            {
                bOtherSizeMatchRateFound = true;
                otherSizeMatchRateMode   = i;
            }

            if ( pDisplay->aModes[i].rasterInfo.width == pVideoMode->rasterInfo.width && pDisplay->aModes[i].rasterInfo.height == pVideoMode->rasterInfo.height )
            {
                if ( bRateMatches )
                {
                    return i; // exact
                }

                // Fixed: Fall back to the same size at the closest available rate. Nothing matched before when the
                // requested rate was absent, so the game silently ran at the first listed mode.
                const uint32_t rateDistance = pDisplay->aModes[i].refreshRate > pVideoMode->refreshRate ? pDisplay->aModes[i].refreshRate - pVideoMode->refreshRate : pVideoMode->refreshRate - pDisplay->aModes[i].refreshRate;
                if ( !bSameSizeOtherRateFound || rateDistance < sameSizeOtherRateDistance )
                {
                    bSameSizeOtherRateFound   = true;
                    sameSizeOtherRateDistance = rateDistance;
                    sameSizeOtherRateMode     = i;
                }
            }
        }
    }

    if ( bSameSizeOtherRateFound )
    {
        return sameSizeOtherRateMode;
    }

    if ( bOtherSizeMatchRateFound )
    {
        return otherSizeMatchRateMode;
    }

    return otherSizeAnyRateMode; // 0 when no mode has the requested bit depth
}

bool J3DAPI JonesMain_CurDisplaySupportsBPP(const JonesDisplaySettings* pSettings, size_t bpp)
{
    // Altered: Was the DirectX 9 branch; the rule needs no D3D names, so it is now the only one
    // and also serves the Null platform. The paused DirectX 6 build would need its format query back.
    J3D_UNUSED(pSettings);
    if ( bpp == 24 || bpp == 32 ) return 1;

    return false;
}
