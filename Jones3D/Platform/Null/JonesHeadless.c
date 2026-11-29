// Added: the headless run the platform columns share. This is the run logic (JonesHeadless_Run),
// not the entry point: main() lives in main.c (Null column) and Platform/Babylon/main.cpp (Babylon
// column). It runs the real game loop the way
// WinMain, Indy3D_WinMain and wkernel_Run do on Windows, in the same order:
// global reset, Startup (JonesMain_Startup failing means JonesMain_Shutdown and a
// nonzero exit), then JonesMain_Process() until the engine quits or the frame limit is
// reached, then JonesMain_Shutdown. The Windows-only parts of that boot chain stay
// behind: the retail mutex, the Win32 signal handler, window creation and the
// stdWin95 window/instance/Guid registration.
//
// Usage: Jones3D-headless [--user-dir <dir>] [--load <save.nds>] [--data <dir>] [--hash-data <dir>] [--frames <n>] [--step <msec>] [--draw-step <msec>] [--fixed-tick <hz>] [--state <file>] [--input <file>] [--capture <file>] [--draw-trace <file>] [--runs <n>] [--screenshot-dir <dir> --screenshot-at <n>[,<n>...]]
//   --user-dir writes Jones.cfg, logs and savegames in the given directory, created when missing.
//            The default is "" (the working directory), so headless traces keep today's paths.
//   --load   answers the load-game dialog once with the given path; needs the
//            "startMode = 1" (load game) entry in Jones.cfg, like on Windows.
//   --data   the game data folder to use for this run, ahead of the automatic search.
//   --hash-data prints the known-file hash rows for the data in the folder, then exits.
//   --frames frame limit of the engine's own game-state frame counter (default 1000).
//   --step   milliseconds of virtual time each JonesMain_Process call advances the clock by
//            (default 33). 0 keeps the real clock and makes the run nondeterministic again.
//   --draw-step (dev) with a fixed tick, milliseconds the virtual clock advances per drawn frame;
//            default is --step, clamped to the tick step when --input is given so each tick sees
//            its own key state. Smaller values produce draw-only frames between simulation ticks.
//   --fixed-tick (dev) override engine.sim.fixedTick for this run: the simulation tick rate in Hz.
//            Without it the run stays off, even though the Enhanced build defaults the option on.
//            50 is the option's rate; 30, 60 and 120 are kept for dev comparisons, and other
//            values clamp to the nearest of those. QOL-off/Retail builds ignore it.
//   --state  writes the final state block, plus one line per active thing, to a file. It starts
//            with one "cvar <name> <value>" line per simulation cvar of the run (ADR-0020), so a
//            trace says which profile produced it; everything after those lines is as it was.
//   --input  runs a scripted-input file: "frame <n>: cmd <command>" lines run console commands,
//            "frame <n>: key <name|number> down|up" lines press keys at engine frame <n>, and
//            "frame <n>: control <name> down|up" lines press an engine control function through a
//            developer key (for example the Modern quick whip, which the headless run has no
//            default pad binding for, and the lighter toggle, whose scripted key L did not reach
//            the weapon code in report saves).
//            A malformed script aborts the run before startup, so the same script keeps a run
//            deterministic like every other aspect of the run.
//   --runs   runs the whole game n times in one process (1 to 3, default 1), resetting every
//            global between runs; --state is written from the last run only. Developer check.
//   --capture records every renderer forwarder call of the run into an RCAP v1 capture file.
//            The game opens it during JonesMain_Startup (once the host services exist) and closes
//            it during JonesMain_Shutdown. The column named in its header is "babylon" for the
//            Babylon column and "null" otherwise.
//   --draw-trace (dev) writes one line per drawn frame after the scene draw: tick, interpolation
//            alpha, player and camera pose, three player joint world positions and the active
//            puppet tracks. Works with the fixed tick on or off; inert without the option.
//   --render (Babylon column only) the render device std3D draws with: "null" (the default) records
//            the frames and draws nothing; "gpu" is the SDL GPU device without a window (set
//            SDL_VIDEO_DRIVER=offscreen where there is no display). The Babylon main() takes it out
//            of the arguments before they reach JonesHeadless_Run.
//   --screenshot-dir <dir> --screenshot-at <n>[,<n>...] (Babylon column only, with --render gpu)
//            writes <dir>/frame-<n>.bmp after the chosen present counts, like the windowed build.
//            The counts are presents, not engine frames; the Babylon main() takes both options out
//            of the arguments before they reach JonesHeadless_Run.
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Jones3D/Main/JonesDataLocate.h>
#include <Jones3D/Main/JonesFixedTick.h>
#include <Jones3D/Main/JonesGlobals.h>
#include <Jones3D/Main/JonesMain.h>
#include <Jones3D/Platform/Null/JonesPlatformNull.h>

#include <sith/Devices/sithConsole.h>
#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithSector.h>
#include <sith/World/sithWorld.h>

#include <std/General/stdPlatform.h>
#include <std/General/stdUserDir.h>
#include <std/Null/stdControlNull.h>
#include <std/Null/stdCvarNull.h>
#include <std/Null/stdPlatformNull.h>
#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>

#define HEADLESS_DEFAULT_FRAMES    1000
#define HEADLESS_DEFAULT_STEP      33
#define HEADLESS_MAX_STEP          1000
#define HEADLESS_DEFAULT_RUNS      1
#define HEADLESS_MAX_RUNS          3
#define HEADLESS_PRINT_INTERVAL    100

// Added: Scripted input (--input) constants: one parsed event per "frame <n>: <event>" line.
#define HEADLESS_INPUT_MAX_EVENTS         100000
#define HEADLESS_INPUT_MAX_LINE           512
#define HEADLESS_INPUT_MAX_TEXT           (HEADLESS_INPUT_MAX_LINE + 1)
#define HEADLESS_INPUT_INITIAL_CAPACITY   1024

// Added: --input event types.
typedef enum HeadlessInputEventType
{
    HEADLESS_INPUT_EVENT_CMD = 0,
    HEADLESS_INPUT_EVENT_KEY,
    HEADLESS_INPUT_EVENT_CONTROL,
} HeadlessInputEventType;

// Added: One parsed "frame <n>: <event>" line. aText keeps the trimmed original text for
// the "input frame=..." print; the rest is the already validated event payload.
typedef struct HeadlessInputEvent
{
    size_t                 frame;    // JonesMain_GetFrameCount() value the event fires on
    HeadlessInputEventType type;
    char                   aText[HEADLESS_INPUT_MAX_TEXT]; // trimmed original event text
    const char*            pCmdText; // HEADLESS_INPUT_EVENT_CMD: points into aText, the command payload
    int                    keyId;    // HEADLESS_INPUT_EVENT_KEY: raw key id, see stdControl_UpdateKeyState
    size_t                 controlIndex; // HEADLESS_INPUT_EVENT_CONTROL: index into aInputControlNames
    int                    bPressed; // HEADLESS_INPUT_EVENT_KEY/CONTROL: 1 = down, 0 = up
} HeadlessInputEvent;

// Added: the Babylon column's main() also takes --render (see the usage comment at the top).
#ifdef J3D_PLATFORM_BABYLON
#define HEADLESS_RENDER_USAGE " [--render null|gpu, default null] [--screenshot-dir <dir> --screenshot-at <n>[,<n>...], gpu only]"
#else
#define HEADLESS_RENDER_USAGE ""
#endif

static void Headless_PrintUsage(const char* pProgramName)
{
    fprintf(stderr, "usage: %s [--user-dir <dir>] [--load <save.nds>] [--data <dir>] [--hash-data <dir>] [--frames <n, default %d>] [--step <msec, default %d>] [--draw-step <msec, default step>] [--fixed-tick <hz, default off>] [--state <file>] [--input <file>] [--capture <file>] [--draw-trace <file>] [--runs <n, default %d, max %d>]" HEADLESS_RENDER_USAGE "\n",
        pProgramName ? pProgramName : "Jones3D-headless", HEADLESS_DEFAULT_FRAMES, HEADLESS_DEFAULT_STEP, HEADLESS_DEFAULT_RUNS, HEADLESS_MAX_RUNS);
}

// Added: --input helpers. The script is parsed once, completely, before JonesMain_Startup, so a
// bad script aborts the run with exit code 1 before any engine code runs and a good script feeds
// identical events to the engine every run.
static HeadlessInputEvent* apInputEvents = NULL; // parsed events, malloc'd, freed in main
static size_t numInputEvents   = 0;
static size_t maxInputEvents   = 0;
static size_t nextInputEvent   = 0;    // index of the next event to fire in the main loop

// Added: Key id for every named key the script accepts, case-insensitively. The ids are the
// engine key numbers (DirectInput scan codes, see std/General/stdKeys.h) plus the mouse button
// ids from stdControl.
typedef struct HeadlessInputKeyName
{
    const char* pName;
    unsigned int keyId;
} HeadlessInputKeyName;

static const HeadlessInputKeyName aInputKeyNames[] =
{
    { "up",     STDKEY_UP },
    { "down",   STDKEY_DOWN },
    { "left",   STDKEY_LEFT },
    { "right",  STDKEY_RIGHT },
    { "space",  STDKEY_SPACE },
    { "ctrl",   STDKEY_LCONTROL },
    { "alt",    STDKEY_LMENU },
    { "shift",  STDKEY_LSHIFT },
    { "enter",  STDKEY_RETURN },
    { "mouse1", STDCONTROL_KID_MOUSE_LBUTTON },
    { "mouse2", STDCONTROL_KID_MOUSE_RBUTTON },
};

// Added: Control functions the "control" verb can press, each with the developer key it is bound
// to. The Modern quick whip has no default keyboard binding in the headless run (which keeps the
// engine's default bindings). Scripted keys for the lighter (key L) did not reach the weapon code
// in report saves, so the lighter toggle is pressed through this verb too. The name is matched
// case-insensitively.
typedef struct HeadlessInputControlName
{
    const char* pName;
    SithControlFunction functionId;
    unsigned int keyId; // the entry's own developer key, see the note below
} HeadlessInputControlName;

static const HeadlessInputControlName aInputControlNames[] =
{
    { "quickwhip", SITHCONTROL_QUICKWHIP,      STDKEY_F1 },
    { "lighter",   SITHCONTROL_LIGHTERTOGGLE,  STDKEY_F2 },
};

// Added: the developer key each entry is bound to, one per entry: a control the script presses
// later must not reuse the key an earlier one bound. The headless run keeps the engine's default
// bindings, so a function the windowed build takes from the pad is bound here on its own key once
// and then pressed through the ordinary key path. F1 and F2 are free in the default bindings and
// mapped by both platform columns.
static bool Headless_bInputControlBound[STD_ARRAYLEN(aInputControlNames)];

// True when the token names this key, ignoring case.
static bool Headless_InputIsKeyName(const char* pToken, const char* pName)
{
    do
    {
        if ( tolower((unsigned char)*pToken) != tolower((unsigned char)*pName) )
        {
            return false;
        }

        ++pToken;
        ++pName;
    } while ( *pToken && *pName );

    return *pToken == *pName;
}

// Trims whitespace in place: returns the first non-space character and shortens the string
// with a '\0' behind the last non-space one.
static char* Headless_InputTrim(char* pLine)
{
    while ( *pLine != '\0' && isspace((unsigned char)*pLine) )
    {
        ++pLine;
    }

    size_t len = strlen(pLine);
    while ( len > 0 && isspace((unsigned char)pLine[len - 1]) )
    {
        pLine[--len] = '\0';
    }

    return pLine;
}

// Returns the next whitespace-separated token from *ppCursor as '\0'-terminated text and
// advances the cursor behind it, or NULL when the text is spent.
static char* Headless_InputNextToken(char** ppCursor)
{
    char* pCursor = *ppCursor;
    while ( *pCursor != '\0' && isspace((unsigned char)*pCursor) )
    {
        ++pCursor;
    }

    if ( *pCursor == '\0' )
    {
        *ppCursor = pCursor;
        return NULL;
    }

    char* pToken = pCursor;
    while ( *pCursor != '\0' && !isspace((unsigned char)*pCursor) )
    {
        ++pCursor;
    }

    if ( *pCursor != '\0' )
    {
        *pCursor++ = '\0';
    }

    *ppCursor = pCursor;
    return pToken;
}

// Returns the key id for a script key name/number (STDCONTROL_MAX_KEYID-sized unsigned decimal),
// or ((unsigned int)-1) when the name is unknown or the number is out of range.
static unsigned int Headless_InputParseKeyId(const char* pToken)
{
    if ( isdigit((unsigned char)pToken[0]) )
    {
        char* pEnd = NULL;
        unsigned long keyId = strtoul(pToken, &pEnd, 10);
        if ( !pEnd || *pEnd || keyId >= STDCONTROL_MAX_KEYID )
        {
            return (unsigned int)-1;
        }

        return (unsigned int)keyId;
    }

    for ( size_t i = 0; i < sizeof(aInputKeyNames) / sizeof(aInputKeyNames[0]); ++i )
    {
        if ( Headless_InputIsKeyName(pToken, aInputKeyNames[i].pName) )
        {
            return aInputKeyNames[i].keyId;
        }
    }

    return (unsigned int)-1;
}

// Parses one "frame <n>: <event>" line into the apInputEvents slot at numInputEvents. On any
// problem it prints "ERROR: Jones3D-headless: <file>:<line>: <reason>" to stderr and returns false.
static bool Headless_InputParseLine(const char* pPath, size_t lineNum, char* aLine)
{
    char* pText = Headless_InputTrim(aLine);
    if ( *pText == '\0' || *pText == '#' )
    {
        return true; // ignore blank lines and comments
    }

    // Prefix "frame <n>:" — the number is read in place, so the ':' may abut it ("frame 10: cmd").
    if ( strncmp(pText, "frame", 5) != 0
        || (pText[5] != '\0' && !isspace((unsigned char)pText[5])) )
    {
        fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: missing 'frame <n>:' prefix!\n", pPath, lineNum);
        return false;
    }

    char* pCursor = pText + 5;
    while ( *pCursor != '\0' && isspace((unsigned char)*pCursor) )
    {
        ++pCursor;
    }

    if ( !isdigit((unsigned char)*pCursor) )
    {
        fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: missing 'frame <n>:' prefix!\n", pPath, lineNum);
        return false;
    }

    char* pEnd = NULL;
    unsigned long frame = strtoul(pCursor, &pEnd, 10);
    while ( *pEnd != '\0' && isspace((unsigned char)*pEnd) )
    {
        ++pEnd;
    }

    if ( *pEnd != ':' )
    {
        fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: missing 'frame <n>:' prefix!\n", pPath, lineNum);
        return false;
    }

    pEnd++;
    char* pEventText = Headless_InputTrim(pEnd);
    if ( *pEventText == '\0' )
    {
        fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: missing event text after 'frame %lu:'!\n", pPath, lineNum, frame);
        return false;
    }

    if ( numInputEvents > 0 && (size_t)frame < apInputEvents[numInputEvents - 1].frame )
    {
        fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: events must be in non-decreasing frame order!\n", pPath, lineNum);
        return false;
    }

    if ( numInputEvents == HEADLESS_INPUT_MAX_EVENTS )
    {
        fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: input script has more than %d events!\n", pPath, lineNum, HEADLESS_INPUT_MAX_EVENTS);
        return false;
    }

    if ( numInputEvents == maxInputEvents )
    {
        size_t newMax = maxInputEvents ? maxInputEvents * 2 : HEADLESS_INPUT_INITIAL_CAPACITY;
        HeadlessInputEvent* pEvents = realloc(apInputEvents, newMax * sizeof(HeadlessInputEvent));
        if ( !pEvents )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: out of memory reading input script!\n", pPath, lineNum);
            return false;
        }

        apInputEvents = pEvents;
        maxInputEvents = newMax;
    }

    // From here on the new event is built in its final slot; pEvent keeps all of it.
    HeadlessInputEvent* pEvent = &apInputEvents[numInputEvents];
    memset(pEvent, 0, sizeof(*pEvent));
    strcpy_s(pEvent->aText, sizeof(pEvent->aText), pText);
    pEvent->frame = (size_t)frame;

    // The verb decides the event kind; both commands and keys are fully validated here so
    // firing cannot fail at run time.
    char* pEventCursor = pEventText;
    char* pVerb = Headless_InputNextToken(&pEventCursor);
    if ( strcmp(pVerb, "cmd") == 0 )
    {
        pEvent->type     = HEADLESS_INPUT_EVENT_CMD;
        pEvent->pCmdText = Headless_InputTrim(pEventCursor);
        if ( *pEvent->pCmdText == '\0' )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: missing command text after 'cmd'!\n", pPath, lineNum);
            return false;
        }

        // sithConsole_ExeCommand copies the command into a 128 char buffer, like the
        // interactive Jones console line, so longer commands would not run as written.
        if ( strlen(pEvent->pCmdText) >= 127 )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: command text longer than 126 characters!\n", pPath, lineNum);
            return false;
        }

        // pCmdText pointed into the parse line so far; re-base it into the stored text copy.
        pEvent->pCmdText = pEvent->aText + (pEvent->pCmdText - pText);
    }
    else if ( strcmp(pVerb, "key") == 0 )
    {
        char* pKeyToken = Headless_InputNextToken(&pEventCursor);
        if ( !pKeyToken )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: missing key name after 'key'!\n", pPath, lineNum);
            return false;
        }

        char* pStateToken = Headless_InputNextToken(&pEventCursor);
        if ( !pStateToken )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: missing 'down' or 'up' after key '%s'!\n", pPath, lineNum, pKeyToken);
            return false;
        }

        unsigned int keyId = Headless_InputParseKeyId(pKeyToken);
        if ( keyId == (unsigned int)-1 )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: unknown key '%s'!\n", pPath, lineNum, pKeyToken);
            return false;
        }

        if ( strcmp(pStateToken, "down") != 0 && strcmp(pStateToken, "up") != 0 )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: expected 'down' or 'up', got '%s'!\n", pPath, lineNum, pStateToken);
            return false;
        }

        if ( Headless_InputNextToken(&pEventCursor) )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: unexpected text after key event!\n", pPath, lineNum);
            return false;
        }

        pEvent->type     = HEADLESS_INPUT_EVENT_KEY;
        pEvent->keyId    = (int)keyId;
        pEvent->bPressed = strcmp(pStateToken, "down") == 0;
    }
    else if ( strcmp(pVerb, "control") == 0 )
    {
        char* pControlToken = Headless_InputNextToken(&pEventCursor);
        if ( !pControlToken )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: missing control name after 'control'!\n", pPath, lineNum);
            return false;
        }

        char* pStateToken = Headless_InputNextToken(&pEventCursor);
        if ( !pStateToken )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: missing 'down' or 'up' after control '%s'!\n", pPath, lineNum, pControlToken);
            return false;
        }

        size_t controlIndex = (size_t)-1;
        for ( size_t i = 0; i < sizeof(aInputControlNames) / sizeof(aInputControlNames[0]); ++i )
        {
            if ( Headless_InputIsKeyName(pControlToken, aInputControlNames[i].pName) )
            {
                controlIndex = i;
                break;
            }
        }

        if ( controlIndex == (size_t)-1 )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: unknown control '%s'!\n", pPath, lineNum, pControlToken);
            return false;
        }

        if ( strcmp(pStateToken, "down") != 0 && strcmp(pStateToken, "up") != 0 )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: expected 'down' or 'up', got '%s'!\n", pPath, lineNum, pStateToken);
            return false;
        }

        if ( Headless_InputNextToken(&pEventCursor) )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: unexpected text after control event!\n", pPath, lineNum);
            return false;
        }

        pEvent->type         = HEADLESS_INPUT_EVENT_CONTROL;
        pEvent->controlIndex = controlIndex;
        pEvent->bPressed     = strcmp(pStateToken, "down") == 0;
    }
    else
    {
        fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: unknown event '%s'!\n", pPath, lineNum, pVerb);
        return false;
    }

    ++numInputEvents;

    return true;
}

// Reads and parses a whole --input script file. The script is fully validated before startup,
// so any parse error prints one "ERROR: Jones3D-headless: <file>:<line>: <reason>" and returns
// false without leaving a half-parsed array behind.
static bool Headless_InputLoadFile(const char* pPath)
{
    FILE* pFile = NULL;
    if ( fopen_s(&pFile, pPath, "r") != 0 )
    {
        pFile = NULL;
    }

    if ( !pFile )
    {
        fprintf(stderr, "ERROR: Jones3D-headless: cannot open input script '%s'!\n", pPath);
        return false;
    }

    // fgets stops at 512 bytes of read data, so a longer line ends without a newline in the
    // buffer while the file continues below. Measure each line's content without its trailing
    // newline/CR and reject every line that is actually longer than the cap, so splitting
    // cannot smuggle an overlong line (or its remainder) through, EOF or not.
    char aLine[HEADLESS_INPUT_MAX_LINE + 2];
    size_t lineNum = 0;
    while ( fgets(aLine, sizeof(aLine), pFile) )
    {
        ++lineNum;
        size_t lineLen = strlen(aLine); // measured before trimming removes the '\n'
        if ( lineLen > 0 && aLine[lineLen - 1] == '\n' )
        {
            --lineLen;
            if ( lineLen > 0 && aLine[lineLen - 1] == '\r' )
            {
                --lineLen;
            }
        }

        if ( lineLen > HEADLESS_INPUT_MAX_LINE )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: %s:%zu: line longer than %d characters!\n", pPath, lineNum, HEADLESS_INPUT_MAX_LINE);
            fclose(pFile);
            return false;
        }

        if ( !Headless_InputParseLine(pPath, lineNum, aLine) )
        {
            fclose(pFile);
            return false;
        }
    }

    bool bFailed = ferror(pFile) != 0;
    fclose(pFile);
    if ( bFailed )
    {
        fprintf(stderr, "ERROR: Jones3D-headless: read error in input script '%s'!\n", pPath);
        return false;
    }

    return true;
}

// Fires every pending input event whose frame is due at the given engine frame count, in file
// order. Commands go through sithConsole_ExeCommand, keys through the platform column's device seam
// (stdControl_QueueKeyEvent), which queues them: a key takes effect at the next
// stdControl_ReadControls, in both columns.
static void Headless_InputFireDue(size_t frameCount)
{
    while ( nextInputEvent < numInputEvents && apInputEvents[nextInputEvent].frame <= frameCount )
    {
        HeadlessInputEvent* pEvent = &apInputEvents[nextInputEvent];
        printf("input frame=%zu %s\n", pEvent->frame, pEvent->aText);

        if ( pEvent->type == HEADLESS_INPUT_EVENT_CMD )
        {
            sithConsole_ExeCommand(pEvent->pCmdText);
        }
        else if ( pEvent->type == HEADLESS_INPUT_EVENT_CONTROL )
        {
            // Added: bind the control function to its own developer key once, then press that key
            // through the ordinary device seam. The windowed build binds these functions from the
            // pad (LB for the Modern quick whip); the headless run keeps the engine's default
            // bindings, which do not include a pad, so this is the dev seam that drives the same
            // action. Each entry has its own key, so a control the script presses later never
            // presses an earlier one's.
            const HeadlessInputControlName* pControl = &aInputControlNames[pEvent->controlIndex];
            if ( !Headless_bInputControlBound[pEvent->controlIndex] )
            {
                sithControl_BindControl(pControl->functionId, pControl->keyId, (SithControlBindFlag)0);
                Headless_bInputControlBound[pEvent->controlIndex] = true;
            }

            if ( !stdControl_QueueKeyEvent((int)pControl->keyId, pEvent->bPressed) )
            {
                printf("WARNING: Jones3D-headless: input frame=%zu: control key %d can't be delivered on this platform\n",
                    pEvent->frame, (int)pControl->keyId);
            }
        }
        else
        {
            // Altered: the key now enters through the column's device seam instead of reaching
            // stdControl_UpdateKeyState directly. Both columns queue it, so it takes effect at the
            // next stdControl_ReadControls; applying it at once, as the Null column used to, lost
            // its press count to that read's clear of the per-read state.
            if ( !stdControl_QueueKeyEvent(pEvent->keyId, pEvent->bPressed) )
            {
                printf("WARNING: Jones3D-headless: input frame=%zu: key %d can't be delivered on this platform\n",
                    pEvent->frame, pEvent->keyId);
            }
        }

        ++nextInputEvent;
    }
}

// Releases the parsed input script array. Safe to call at any point, even when the
// load failed midway, since every error path above leaves the state consistent.
static void Headless_InputFree(void)
{
    free(apInputEvents);
    apInputEvents = NULL;
    numInputEvents = 0;
    maxInputEvents = 0;
    nextInputEvent = 0;
}

static size_t Headless_CountActiveThings(const SithWorld* pWorld)
{
    size_t numActive = 0;
    if ( pWorld && pWorld->aThings )
    {
        for ( size_t i = 0; i < pWorld->numThings; ++i )
        {
            if ( pWorld->aThings[i].type != SITH_THING_FREE )
            {
                ++numActive;
            }
        }
    }

    return numActive;
}

static int Headless_GetPlayerSectorIndex(const SithThing* pPlayerThing)
{
    if ( !sithWorld_g_pCurrentWorld || !pPlayerThing || !pPlayerThing->pInSector )
    {
        return -1;
    }

    return sithSector_GetSectorIndex(pPlayerThing->pInSector);
}

// Prints one run-state line: frame count, game time, player position, sector index,
// health and thing counts, with %.6f values so two runs can be diffed.
static void Headless_PrintRunState(size_t frameCount)
{
    const SithWorld* pWorld  = sithWorld_g_pCurrentWorld;
    const SithThing* pPlayer = sithPlayer_g_pLocalPlayerThing;

    float gameTime = sithTime_g_secGameTime;
    rdVector3 playerPos = { 0.0f, 0.0f, 0.0f };
    float playerHealth   = 0.0f;
    if ( pPlayer )
    {
        playerPos     = pPlayer->pos;
        playerHealth  = pPlayer->thingInfo.actorInfo.health;
    }

    size_t numThings = pWorld ? pWorld->numThings : 0;

    printf("state frame=%zu gameTime=%.6f playerPos=%.6f %.6f %.6f playerSector=%d playerHealth=%.6f things=%zu activeThings=%zu\n",
        frameCount,
        (double)gameTime,
        (double)playerPos.x, (double)playerPos.y, (double)playerPos.z,
        Headless_GetPlayerSectorIndex(pPlayer),
        (double)playerHealth,
        numThings,
        Headless_CountActiveThings(pWorld));
}

// Writes the final comparison block: the simulation cvars of the run, then the state line values
// plus every active thing's index, type and position, one per line.
static bool Headless_WriteStateFile(const char* pPath, size_t frameCount)
{
    // Added: binary mode, so the file holds '\n' line ends on every host and the state bytes
    // compare equal across columns (text mode writes "\r\n" on Windows).
    FILE* pFile = NULL;
    if ( fopen_s(&pFile, pPath, "wb") != 0 )
    {
        pFile = NULL;
    }

    if ( !pFile )
    {
        fprintf(stderr, "ERROR: Jones3D-headless: cannot open state file '%s' for writing!\n", pPath);
        return false;
    }

    const SithWorld* pWorld  = sithWorld_g_pCurrentWorld;
    const SithThing* pPlayer = sithPlayer_g_pLocalPlayerThing;

    float gameTime = sithTime_g_secGameTime;
    rdVector3 playerPos = { 0.0f, 0.0f, 0.0f };
    float playerHealth   = 0.0f;
    if ( pPlayer )
    {
        playerPos     = pPlayer->pos;
        playerHealth  = pPlayer->thingInfo.actorInfo.health;
    }

    // Added: one line per simulation cvar, in the column's index order, so a trace says which
    // profile produced it (ADR-0020). A cvar that does not fit fails the write like every other
    // failure here: a state file with a missing setting would compare clean by accident.
    for ( size_t i = 0; i < stdCvar_GetNumSimulation(); ++i )
    {
        char aName[64];
        char aValue[1025];
        if ( !stdCvar_GetSimulation(i, aName, sizeof(aName), aValue, sizeof(aValue)) )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: simulation cvar %zu does not fit the state file!\n", i);
            fclose(pFile);
            return false;
        }

        fprintf(pFile, "cvar %s %s\n", aName, aValue);
    }

    fprintf(pFile, "frame %zu\n", frameCount);
    fprintf(pFile, "gameTime %.6f\n", (double)gameTime);
    fprintf(pFile, "playerPos %.6f %.6f %.6f\n",
        (double)playerPos.x, (double)playerPos.y, (double)playerPos.z);
    fprintf(pFile, "playerSector %d\n", Headless_GetPlayerSectorIndex(pPlayer));
    fprintf(pFile, "playerHealth %.6f\n", (double)playerHealth);
    fprintf(pFile, "things %zu\n", pWorld ? pWorld->numThings : (size_t)0);
    fprintf(pFile, "activeThings %zu\n", Headless_CountActiveThings(pWorld));

    if ( pWorld && pWorld->aThings )
    {
        for ( size_t i = 0; i < pWorld->numThings; ++i )
        {
            const SithThing* pThing = &pWorld->aThings[i];
            if ( pThing->type == SITH_THING_FREE )
            {
                continue;
            }

            fprintf(pFile, "thing %zu %d %.6f %.6f %.6f\n",
                i, (int)pThing->type,
                (double)pThing->pos.x, (double)pThing->pos.y, (double)pThing->pos.z);
        }
    }

    int bClosed = fclose(pFile) == 0;
    if ( !bClosed )
    {
        fprintf(stderr, "ERROR: Jones3D-headless: failed to flush state file '%s'!\n", pPath);
    }

    return bClosed != 0;
}

int JonesHeadless_Run(int argc, char** argv)
{
    const char* pUserDirPath  = NULL;
    const char* pLoadPath     = NULL;
    const char* pDataPath     = NULL;
    const char* pHashDataPath = NULL;
    const char* pStatePath    = NULL;
    const char* pInputPath    = NULL;
    const char* pCapturePath  = NULL;
    const char* pDrawTracePath = NULL;     // Added: dev-only --draw-trace
    size_t frameLimit         = HEADLESS_DEFAULT_FRAMES;
    unsigned long step        = HEADLESS_DEFAULT_STEP;
    unsigned long drawStep    = 0;         // Added: M9.20 --draw-step, 0 = same as --step
    int           fixedTickHz = -1;        // Added: M9.20 --fixed-tick, -1 = use the cfg
    size_t numRuns            = HEADLESS_DEFAULT_RUNS;

    for ( int i = 1; i < argc; ++i )
    {
        if ( !strcmp(argv[i], "--user-dir") || !strcmp(argv[i], "--load") || !strcmp(argv[i], "--data")
            || !strcmp(argv[i], "--hash-data")
            || !strcmp(argv[i], "--frames") || !strcmp(argv[i], "--step")
            || !strcmp(argv[i], "--draw-step") || !strcmp(argv[i], "--fixed-tick")
            || !strcmp(argv[i], "--state")
            || !strcmp(argv[i], "--input") || !strcmp(argv[i], "--capture")
            || !strcmp(argv[i], "--draw-trace")
            || !strcmp(argv[i], "--runs") )
        {
            if ( i + 1 >= argc )
            {
                fprintf(stderr, "ERROR: Jones3D-headless: %s needs a value!\n", argv[i]);
                Headless_PrintUsage(argv[0]);
                return 1;
            }

            if ( !strcmp(argv[i], "--user-dir") )
            {
                pUserDirPath = argv[++i];
            }
            else if ( !strcmp(argv[i], "--load") )
            {
                pLoadPath = argv[++i];
            }
            else if ( !strcmp(argv[i], "--data") )
            {
                pDataPath = argv[++i];
            }
            else if ( !strcmp(argv[i], "--hash-data") )
            {
                pHashDataPath = argv[++i];
            }
            else if ( !strcmp(argv[i], "--frames") )
            {
                char* pEnd = NULL;
                unsigned long value = strtoul(argv[++i], &pEnd, 10);
                if ( !pEnd || *pEnd || value == 0 || value > 0xFFFFFFFFUL )
                {
                    fprintf(stderr, "ERROR: Jones3D-headless: --frames needs a positive frame count!\n");
                    Headless_PrintUsage(argv[0]);
                    return 1;
                }

                frameLimit = (size_t)value;
            }
            else if ( !strcmp(argv[i], "--step") )
            {
                char* pEnd = NULL;
                unsigned long value = strtoul(argv[++i], &pEnd, 10);
                if ( !pEnd || *pEnd || value > HEADLESS_MAX_STEP )
                {
                    fprintf(stderr, "ERROR: Jones3D-headless: --step needs a millisecond count from 0 to %d!\n", HEADLESS_MAX_STEP);
                    Headless_PrintUsage(argv[0]);
                    return 1;
                }

                step = value;
            }
            else if ( !strcmp(argv[i], "--draw-step") )
            {
                char* pEnd = NULL;
                unsigned long value = strtoul(argv[++i], &pEnd, 10);
                if ( !pEnd || *pEnd || value == 0 || value > HEADLESS_MAX_STEP )
                {
                    fprintf(stderr, "ERROR: Jones3D-headless: --draw-step needs a millisecond count from 1 to %d!\n", HEADLESS_MAX_STEP);
                    Headless_PrintUsage(argv[0]);
                    return 1;
                }

                drawStep = value;
            }
            else if ( !strcmp(argv[i], "--fixed-tick") )
            {
                char* pEnd = NULL;
                long value = strtol(argv[++i], &pEnd, 10);
                if ( !pEnd || *pEnd || value < 0 || value > 1000 )
                {
                    fprintf(stderr, "ERROR: Jones3D-headless: --fixed-tick needs a rate in Hz from 0 to 1000!\n");
                    Headless_PrintUsage(argv[0]);
                    return 1;
                }

                fixedTickHz = (int)value;
            }
            else if ( !strcmp(argv[i], "--runs") )
            {
                char* pEnd = NULL;
                unsigned long value = strtoul(argv[++i], &pEnd, 10);
                if ( !pEnd || *pEnd || value < HEADLESS_DEFAULT_RUNS || value > HEADLESS_MAX_RUNS )
                {
                    fprintf(stderr, "ERROR: Jones3D-headless: --runs needs a count from %d to %d!\n",
                        HEADLESS_DEFAULT_RUNS, HEADLESS_MAX_RUNS);
                    Headless_PrintUsage(argv[0]);
                    return 1;
                }

                numRuns = (size_t)value;
            }
            else if ( !strcmp(argv[i], "--input") )
            {
                pInputPath = argv[++i];
            }
            else if ( !strcmp(argv[i], "--capture") )
            {
                pCapturePath = argv[++i];
            }
            else if ( !strcmp(argv[i], "--draw-trace") )
            {
                pDrawTracePath = argv[++i];
            }
            else
            {
                pStatePath = argv[++i];
            }
        }
        else
        {
            fprintf(stderr, "ERROR: Jones3D-headless: unknown option '%s'!\n", argv[i]);
            Headless_PrintUsage(argv[0]);
            return 1;
        }
    }

    // Added: M9.20 --fixed-tick overrides engine.sim.fixedTick for this run. The override survives
    // the per-run global reset; JonesMain_Startup reads it through JonesFixedTick_Configure.
    // Added: the headless runner must stay off unless asked, even though Enhanced now defaults the
    // option on, so the trace references and headless scripts keep the measured-frame-time loop.
    JonesFixedTick_SetRateOverride(fixedTickHz >= 0 ? fixedTickHz : 0);

    // Added: --input: parse the whole script up front. A malformed script exits 1 before any
    // engine code runs, so a run never starts on a script it cannot honor.
    if ( pInputPath && !Headless_InputLoadFile(pInputPath) )
    {
        Headless_InputFree();
        return 1;
    }

    // Added: --hash-data is a tool: it exits without starting the game, once, whatever --runs says.
    if ( pHashDataPath )
    {
        if ( step )
        {
            stdPlatformNull_UseVirtualClock(0x00100000);
        }

        Jones3D_ResetAllGlobals();
        if ( pUserDirPath && !stdUserDir_Set(pUserDirPath) )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: the user directory path is too long (at most %d bytes)!\n",
                STDUSERDIR_MAXPATH - 1);
            Headless_InputFree();
            return 1;
        }

        int toolResult = JonesDataLocate_HashData(pHashDataPath);
        Headless_InputFree();
        return toolResult;
    }

    int runExitCode = 0;
    for ( size_t run = 0; run < numRuns; ++run )
    {
        // Added: every run starts from the same virtual time and the same fresh globals, so a
        // second run can be compared byte for byte with the first.
        if ( step )
        {
            stdPlatformNull_UseVirtualClock(0x00100000);
        }

        Jones3D_ResetAllGlobals();

        // Added: the user directory, when asked for. The reset above restored the working directory.
        if ( pUserDirPath && !stdUserDir_Set(pUserDirPath) )
        {
            fprintf(stderr, "ERROR: Jones3D-headless: the user directory path is too long (at most %d bytes)!\n",
                STDUSERDIR_MAXPATH - 1);
            Headless_InputFree();
            return 1;
        }

        if ( numRuns > 1 )
        {
            printf("run: %zu of %zu\n", run + 1, numRuns);
        }

        if ( run == 0 )
        {
            printf("clock: %s, step %lu ms\n", step ? "virtual" : "real", step);
        }

        // Added: --data is the first candidate of the automatic game data search.
        if ( pDataPath )
        {
            JonesDataLocate_SetDataPath(pDataPath);
        }

        // Indy3D_WinMain: hand the --load path to the Null load-game dialog, which
        // JonesMain_Startup asks when Jones.cfg is in the load-game start mode.
        if ( pLoadPath )
        {
            JonesPlatformNull_SetLoadPath(pLoadPath);
        }

        // Added: --capture: hand the file to the game, which opens it in JonesMain_Startup after the
        // host services exist and closes it in JonesMain_Shutdown before they are torn down.
        if ( pCapturePath )
        {
#ifdef J3D_PLATFORM_BABYLON
            const char* pCaptureColumn = "babylon";
#else
            const char* pCaptureColumn = "null";
#endif
            JonesMain_SetCapture(pCapturePath, pCaptureColumn);
        }

        // Added: every run replays the script from its first event.
        nextInputEvent = 0;

        // Added: the per-run global reset dropped the control bindings, so every run binds its
        // developer keys again instead of pressing a key nothing is bound to.
        STD_ZEROMEM(Headless_bInputControlBound, sizeof(Headless_bInputControlBound));

        // wkernel_Run: the Startup callback (the WinMain.c Startup wrapper's logic).
        if ( JonesMain_Startup("") )
        {
            JonesMain_Shutdown();
            fprintf(stderr, "ERROR: Jones3D-headless: JonesMain_Startup failed, exiting nonzero!\n");
            Headless_InputFree();
            return 1;
        }

        // Added: dev-only --draw-trace. Open it after startup so the path is final, and reopen it
        // for each run so a multi-run trace only describes the last run.
        if ( pDrawTracePath && !JonesFixedTick_OpenDrawTrace(pDrawTracePath) )
        {
            JonesMain_Shutdown();
            Headless_InputFree();
            return 1;
        }

        // Added: M9.20. With a fixed tick the run is bounded by simulation ticks, so --frames and
        // the state-file frame line count ticks and the same --frames gives the same game time
        // however many draw-only frames fit between ticks. The virtual clock advances by the draw
        // step; without a fixed tick this is exactly --step.
        const bool bFixedTick  = JonesFixedTick_IsEnabled();
        unsigned long renderStep = step;
        if ( bFixedTick && step )
        {
            if ( drawStep )
            {
                renderStep = drawStep;
            }
            else if ( numInputEvents && step > JonesFixedTick_GetStepMsec() )
            {
                // Added: a scripted-input run must see the same key state on every tick however
                // the draw step is chosen. With --step larger than the tick, one process call
                // would run several ticks with one input snapshot; clamp the implicit draw step
                // to the tick so each tick samples the script at its own frame. An explicit
                // --draw-step still wins, as the key proof's draw-step variants require.
                renderStep = JonesFixedTick_GetStepMsec();
            }
        }
        if ( bFixedTick )
        {
            JonesFixedTick_SetTickLimit(frameLimit);
            if ( run == 0 )
            {
                printf("fixed tick: rate %d Hz, step %u ms, draw step %lu ms, --frames counts ticks\n",
                    JonesFixedTick_GetRateHz(), JonesFixedTick_GetStepMsec(), renderStep);
            }
        }

        // wkernel_Run: the main loop until JonesMain_Process() returns -1 (or 1 to finish),
        // stopped by the frame limit. Frames are counted by the engine's own counter, which
        // only advances once the game state is reached; with a fixed tick they are ticks.
        int exitCode    = 0;
        const char* pStopReason = NULL;
        size_t frameCount       = 0;
        size_t nextMilestone    = HEADLESS_PRINT_INTERVAL;
        size_t numProcessCalls  = 0;
        while ( 1 )
        {
            ++numProcessCalls;

            // Added: a fixed-tick run whose game state never opens would never advance its tick
            // count. The cap keeps the runner from looping forever.
            if ( bFixedTick && numProcessCalls > frameLimit * 64 + 100000 )
            {
                exitCode    = 0;
                pStopReason = "fixed-tick iteration safety limit";
                break;
            }

            const size_t progressCount = bFixedTick
                ? JonesFixedTick_GetTickCount()
                : JonesMain_GetFrameCount();

            // Added: --input: fire every pending scripted event whose frame is due at the current
            // engine frame count, in file order, just before the engine processes the frame.
            Headless_InputFireDue(progressCount);

            int result = JonesMain_Process();

            // Added: fixed time step: the engine clock moves exactly one frame's worth of time per
            // processed frame, so a run does not depend on the wall clock anymore.
            if ( renderStep )
            {
                stdPlatformNull_AdvanceClock((uint32_t)renderStep);
            }

            if ( result == -1 )
            {
                exitCode    = 1;
                pStopReason = "JonesMain_Process() returned -1 (engine quit)";
                break;
            }

            if ( result == 1 )
            {
                exitCode    = 1;
                pStopReason = "JonesMain_Process() returned 1 (finish requested)";
                break;
            }

            if ( result )
            {
                // Added: Same answer as wkernel_Run for results it does not handle.
                fprintf(stdout, "WARNING: Jones3D-headless: Unhandled result code: %d, skipping...\n", result);
            }

            frameCount = bFixedTick ? JonesFixedTick_GetTickCount() : JonesMain_GetFrameCount();
            while ( frameCount >= nextMilestone )
            {
                Headless_PrintRunState(nextMilestone);
                nextMilestone += HEADLESS_PRINT_INTERVAL;
            }

            if ( frameCount >= frameLimit )
            {
                exitCode    = 0;
                pStopReason = "frame limit reached";
                break;
            }
        }

        // Capture the state before shutdown frees the world. Only the last run writes --state.
        Headless_PrintRunState(frameCount);
        if ( pStatePath && run + 1 == numRuns && !Headless_WriteStateFile(pStatePath, frameCount) )
        {
            if ( !exitCode )
            {
                exitCode = 2;
            }
        }

        // Added: --input: report scripted events that outlived the run.
        if ( nextInputEvent < numInputEvents )
        {
            printf("WARNING: Jones3D-headless: %zu input events never fired\n", numInputEvents - nextInputEvent);
        }

        JonesMain_Shutdown();

        // Added: close the dev trace before the next run reopens it.
        JonesFixedTick_CloseDrawTrace();

        printf("stopped: %s (frames=%zu)\n", pStopReason ? pStopReason : "unknown reason", frameCount);
        if ( bFixedTick )
        {
            printf("fixed tick: %zu rendered frames for %zu ticks\n", numProcessCalls, frameCount);
        }

        if ( exitCode )
        {
            runExitCode = exitCode;
            break;
        }
    }

    Headless_InputFree();
    return runExitCode;
}
