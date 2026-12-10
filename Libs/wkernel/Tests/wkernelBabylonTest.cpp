// Added: Unity Fixture suite for the Babylon column's platform side of wkernel
// (Libs/wkernel/wkernelBabylon.cpp). There is no test executable of the Babylon column that
// already links wkernel (Jones3D/Main/Tests is not built in the native columns), so this small
// suite covers wkernel_PeekProcessEvents' activation-callback order and its WM_QUIT answer,
// wkernel_ProcessEvents' first-event wake-up and wkernel_SetWindowSize through a fresh
// StdBabylonContext whose platform is a babylon::platform::NullPlatform with one created window
// as pWindow. The pump behind it is the real stdBabylonEvents.cpp, compiled into this executable
// with J3D_TEST so its ResetForTest is available.
// Adapter test written in C++; the C runner reaches the group through the extern "C" entry.
#include <unity_fixture.h>

#include <memory>

#include <babylon/cvars/Registry.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/Keys.h>
#include <babylon/platform/NullPlatform.h>
#include <babylon/platform/Platform.h>
#include <babylon/platform/Window.h>
#include <babylon/time/NullClock.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>

#include <wkernel/wkernel.h>

TEST_GROUP(wkernelBabylon);

// The linkage the C runner's declaration expects; the TEST_GROUP_RUNNER definition below
// inherits it from this declaration.
extern "C" void TEST_wkernelBabylon_GROUP_RUNNER(void);

namespace
{
    babylon::time::NullClock*        pClock        = nullptr;
    babylon::time::NullClock*        pVirtualClock = nullptr;
    babylon::platform::NullPlatform* pPlatform     = nullptr;
    std::unique_ptr<babylon::platform::Window> pWindow;
    // The context contract wants a registry; wkernel reads no cvar, so this one stays empty.
    babylon::cvars::Registry       cvars;
    StdBabylonContext                context;
    StdBabylonContext*               pSavedContext = nullptr;

    // The activations wkernel handed to the callback, oldest first.
    constexpr int kActivateLogMax = 16;
    int aActivateLog[kActivateLogMax];
    int numActivateLog = 0;

    // The characters wkernel handed to the char callback, oldest first.
    constexpr int kCharLogMax = 32;
    char aCharLog[kCharLogMax];
    int numCharLog = 0;
}

// The intro skip callback under test: counts the calls.
namespace
{
    int numIntroSkips = 0;
}

extern "C" void RecordIntroSkip(void)
{
    ++numIntroSkips;
}

// The activation callback under test: it records what the game window's focus changes arrive as.
extern "C" void J3DAPI RecordActivate(int bActive)
{
    if ( numActivateLog < kActivateLogMax )
    {
        aActivateLog[numActivateLog] = bActive;
    }

    ++numActivateLog;
}

// The char callback under test: it records the characters the game window's text arrives as.
extern "C" void J3DAPI RecordChar(char chr)
{
    if ( numCharLog < kCharLogMax )
    {
        aCharLog[numCharLog] = chr;
    }

    ++numCharLog;
}

// A char callback that removes itself on its first character.
extern "C" void J3DAPI RemoveSelfOnChar(char chr)
{
    if ( numCharLog < kCharLogMax )
    {
        aCharLog[numCharLog] = chr;
    }

    ++numCharLog;
    wkernel_SetCharCallback(nullptr);
}

TEST_SETUP(wkernelBabylon)
{
    pSavedContext = stdBabylon_GetContext();

    pClock        = new babylon::time::NullClock();
    pVirtualClock = new babylon::time::NullClock();
    pPlatform     = new babylon::platform::NullPlatform();
    pWindow       = pPlatform->createWindow({ "wkernel test", { 640, 480 }, false });
    TEST_ASSERT_NOT_NULL(pWindow.get());

    context.pClock          = pClock;
    context.pVirtualClock   = pVirtualClock;
    context.pFileSystem     = nullptr;
    context.pPlatform       = pPlatform;
    context.pScriptPlatform = nullptr;
    context.pWindow         = pWindow.get();
    context.pCvars          = &cvars;
    stdBabylon_SetContext(&context);

    numActivateLog = 0;
    numIntroSkips  = 0;
    numCharLog     = 0;
    stdBabylonEvents_ResetForTest();
    TEST_ASSERT_TRUE(wkernel_SetActivateCallback(RecordActivate) == nullptr);
    TEST_ASSERT_TRUE(wkernel_SetCharCallback(RecordChar) == nullptr);
}

TEST_TEAR_DOWN(wkernelBabylon)
{
    wkernel_SetActivateCallback(nullptr);
    wkernel_SetIntroSkipCallback(nullptr);
    wkernel_SetCharCallback(nullptr);
    stdBabylonEvents_ResetForTest();
    stdBabylon_SetContext(pSavedContext);

    // The window dies before the platform that made it, like the interface requires.
    pWindow.reset();
    delete pPlatform;
    delete pVirtualClock;
    delete pClock;
    pPlatform     = nullptr;
    pVirtualClock = nullptr;
    pClock        = nullptr;
    pSavedContext = nullptr;
}

TEST(wkernelBabylon, PeekProcessEventsDeliversFocusChangesOldestFirstAndAnswersQuit)
{
    pPlatform->pushEvent(babylon::platform::WindowFocusChanged{ pWindow->id(), true });
    pPlatform->pushEvent(babylon::platform::WindowFocusChanged{ pWindow->id() + 1, false });
    pPlatform->pushEvent(babylon::platform::KeyChanged{ pWindow->id(), babylon::platform::Key::W, true, false });
    pPlatform->pushEvent(babylon::platform::WindowFocusChanged{ pWindow->id(), false });
    pPlatform->pushEvent(babylon::platform::QuitRequested{});

    TEST_ASSERT_EQUAL_INT(1, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(2, numActivateLog);
    TEST_ASSERT_EQUAL_INT(1, aActivateLog[0]);
    TEST_ASSERT_EQUAL_INT(0, aActivateLog[1]);

    // The quit answer is the WM_QUIT taken from the queue: the next peek says no, and the
    // focus changes were delivered once.
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(2, numActivateLog);
}

TEST(wkernelBabylon, GameWindowCloseAnswersQuitAndDeliversNoFocus)
{
    pPlatform->pushEvent(babylon::platform::WindowCloseRequested{ pWindow->id() });

    TEST_ASSERT_EQUAL_INT(1, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, numActivateLog);
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
}

TEST(wkernelBabylon, OtherWindowCloseAndInputAnswerNoQuit)
{
    pPlatform->pushEvent(babylon::platform::WindowCloseRequested{ pWindow->id() + 1 });
    pPlatform->pushEvent(babylon::platform::KeyChanged{ pWindow->id(), babylon::platform::Key::Escape, true, false });

    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, numActivateLog);
}

TEST(wkernelBabylon, ProcessEventsWakesOnTheFirstEvent)
{
    // The deactivated game's blocking pump: it answers on the first event taken, delivers its
    // focus change and keeps the quit answer for the event that carries one.
    pPlatform->pushEvent(babylon::platform::WindowFocusChanged{ pWindow->id(), false });

    TEST_ASSERT_EQUAL_INT(0, wkernel_ProcessEvents());
    TEST_ASSERT_EQUAL_INT(1, numActivateLog);
    TEST_ASSERT_EQUAL_INT(0, aActivateLog[0]);

    pPlatform->pushEvent(babylon::platform::QuitRequested{});
    TEST_ASSERT_EQUAL_INT(1, wkernel_ProcessEvents());
}

TEST(wkernelBabylon, ProcessEventsDeliversFocusLossThenRegainInOrder)
{
    // The deactivated game blocks in wkernel_ProcessEvents; each focus event wakes it once, in the
    // order the window system produced them, so JonesMain_OnAppActivate sees the loss and then the
    // regain the way the Win32 WM_ACTIVATE handling delivered them.
    pPlatform->pushEvent(babylon::platform::WindowFocusChanged{ pWindow->id(), false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_ProcessEvents());
    TEST_ASSERT_EQUAL_INT(1, numActivateLog);
    TEST_ASSERT_EQUAL_INT(0, aActivateLog[0]);

    pPlatform->pushEvent(babylon::platform::WindowFocusChanged{ pWindow->id(), true });
    TEST_ASSERT_EQUAL_INT(0, wkernel_ProcessEvents());
    TEST_ASSERT_EQUAL_INT(2, numActivateLog);
    TEST_ASSERT_EQUAL_INT(1, aActivateLog[1]);

    // The focus loss released every held key through the pump, so no input sticks while another
    // window has focus.
    pPlatform->pushEvent(babylon::platform::KeyChanged{ pWindow->id(), babylon::platform::Key::W,
        true, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_TRUE(stdBabylonEvents_InputState().keyDown(babylon::platform::Key::W));
    pPlatform->pushEvent(babylon::platform::WindowFocusChanged{ pWindow->id(), false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_FALSE(stdBabylonEvents_InputState().keyDown(babylon::platform::Key::W));
}

TEST(wkernelBabylon, SetActivateCallbackReturnsThePreviousOne)
{
    // The same answer pattern as wkernel_SetProcessProc: the setter hands back what it replaced.
    TEST_ASSERT_TRUE(wkernel_SetActivateCallback(nullptr) == RecordActivate);
    TEST_ASSERT_TRUE(wkernel_SetActivateCallback(RecordActivate) == nullptr);
}

TEST(wkernelBabylon, SetWindowSizeResizesTheGameWindowAndAnswersSuccess)
{
    TEST_ASSERT_EQUAL_INT(1, wkernel_SetWindowSize(800, 600));

    const babylon::platform::Size size = pWindow->size();
    TEST_ASSERT_EQUAL_INT(800, size.width);
    TEST_ASSERT_EQUAL_INT(600, size.height);
}

TEST(wkernelBabylon, WindowStylesDriveTheGameWindowFullscreenMode)
{
    // The Win32 styles set WS_OVERLAPPEDWINDOW and WS_POPUP; the Babylon answer is the window's
    // windowed/fullscreen mode. The two calls are idempotent and leave the mode as asked.
    TEST_ASSERT_FALSE(pWindow->fullscreen());

    wkernel_SetFullscreenStyle();
    TEST_ASSERT_TRUE(pWindow->fullscreen());

    wkernel_SetFullscreenStyle();
    TEST_ASSERT_TRUE(pWindow->fullscreen());

    wkernel_SetWindowedStyle();
    TEST_ASSERT_FALSE(pWindow->fullscreen());

    wkernel_SetWindowedStyle();
    TEST_ASSERT_FALSE(pWindow->fullscreen());
}

TEST(wkernelBabylon, IntroSkipCallbackTakesTheIntroWindowProcSkipKeys)
{
    using babylon::platform::Key;
    using babylon::platform::KeyChanged;
    using babylon::platform::MouseButton;
    using babylon::platform::MouseButtonChanged;
    const babylon::platform::WindowId id = pWindow->id();

    // Not installed: a skip key calls nothing
    pPlatform->pushEvent(KeyChanged{ id, Key::Escape, true, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    pPlatform->pushEvent(KeyChanged{ id, Key::Escape, false, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, numIntroSkips);

    TEST_ASSERT_TRUE(wkernel_SetIntroSkipCallback(RecordIntroSkip) == nullptr);

    // Other keys, a held key's repeat, a key release and a mouse button press don't skip; neither does an empty pump
    pPlatform->pushEvent(KeyChanged{ id, Key::Space, true, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::F4, true, false });
    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Left, true });
    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Right, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, numIntroSkips);

    // The left button's release skips, once per pump
    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Left, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(1, numIntroSkips);
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(1, numIntroSkips);

    // Escape, Enter and keypad Enter presses skip; a pump with two of them calls once
    pPlatform->pushEvent(KeyChanged{ id, Key::Escape, true, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(2, numIntroSkips);
    pPlatform->pushEvent(KeyChanged{ id, Key::Escape, true, true }); // the repeat of the held key
    pPlatform->pushEvent(KeyChanged{ id, Key::Escape, false, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(2, numIntroSkips);
    pPlatform->pushEvent(KeyChanged{ id, Key::Enter, true, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::KeypadEnter, true, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(3, numIntroSkips);

    // A skip and a quit in one pump: both answered
    pPlatform->pushEvent(KeyChanged{ id, Key::Enter, false, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::Enter, true, false });
    pPlatform->pushEvent(babylon::platform::QuitRequested{});
    TEST_ASSERT_EQUAL_INT(1, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(4, numIntroSkips);

    // Removed again: the setter hands back what it replaced, and nothing is called
    TEST_ASSERT_TRUE(wkernel_SetIntroSkipCallback(nullptr) == RecordIntroSkip);
    pPlatform->pushEvent(KeyChanged{ id, Key::Escape, false, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::Escape, true, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(4, numIntroSkips);
}

TEST(wkernelBabylon, IntroSkipIgnoresTheReleaseOfAClickThatStartedBeforeTheIntro)
{
    using babylon::platform::MouseButton;
    using babylon::platform::MouseButtonChanged;
    const babylon::platform::WindowId id = pWindow->id();

    // The menu activates New Game on the press, closes, and the intro installs its skip callback. The
    // release that follows must not skip the movie.
    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Left, true });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, numIntroSkips);

    TEST_ASSERT_TRUE(wkernel_SetIntroSkipCallback(RecordIntroSkip) == nullptr);
    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Left, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, numIntroSkips);

    // A press and its release in one pump skip once.
    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Left, true });
    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Left, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(1, numIntroSkips);

    // A press in one pump and its release in a later one skip once; the press is then used up.
    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Left, true });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(1, numIntroSkips);
    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Left, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(2, numIntroSkips);

    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Left, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(2, numIntroSkips);

    // Installing the callback again forgets the old press too, so the next skip needs a new one.
    TEST_ASSERT_TRUE(wkernel_SetIntroSkipCallback(nullptr) == RecordIntroSkip);
    TEST_ASSERT_TRUE(wkernel_SetIntroSkipCallback(RecordIntroSkip) == nullptr);
    pPlatform->pushEvent(MouseButtonChanged{ id, MouseButton::Left, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(2, numIntroSkips);
}

TEST(wkernelBabylon, SetCharCallbackReturnsThePreviousOne)
{
    // The same answer pattern as wkernel_SetProcessProc; the setup installed RecordChar.
    TEST_ASSERT_TRUE(wkernel_SetCharCallback(nullptr) == RecordChar);
    TEST_ASSERT_TRUE(wkernel_SetCharCallback(RecordChar) == nullptr);
}

TEST(wkernelBabylon, TextInputDeliversLatin1CodePointsInOrder)
{
    const babylon::platform::WindowId id = pWindow->id();

    // "a1ü": the last code point U+00FC arrives as the Latin-1 byte 0xFC.
    pPlatform->pushEvent(babylon::platform::TextInput{ id, "a1\xC3\xBC" });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(3, numCharLog);
    TEST_ASSERT_EQUAL_INT('a', aCharLog[0]);
    TEST_ASSERT_EQUAL_INT('1', aCharLog[1]);
    TEST_ASSERT_EQUAL_INT(0xFC, static_cast<unsigned char>(aCharLog[2]));

    // A code point above U+00FF (the euro sign, U+20AC) delivers nothing.
    numCharLog = 0;
    pPlatform->pushEvent(babylon::platform::TextInput{ id, "\xE2\x82\xAC" });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, numCharLog);

    // A malformed sequence (a lead byte with no continuation) delivers nothing and does not crash.
    pPlatform->pushEvent(babylon::platform::TextInput{ id, "\xC3" });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, numCharLog);

    // A malformed byte in front of valid text is skipped one byte at a time, never past the end.
    pPlatform->pushEvent(babylon::platform::TextInput{ id, "\xC3" "z" });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(1, numCharLog);
    TEST_ASSERT_EQUAL_INT('z', aCharLog[0]);
}

TEST(wkernelBabylon, TextKeysDeliverTheirControlChars)
{
    using babylon::platform::Key;
    using babylon::platform::KeyChanged;
    const babylon::platform::WindowId id = pWindow->id();

    pPlatform->pushEvent(KeyChanged{ id, Key::Enter, true, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::KeypadEnter, true, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::Backspace, true, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::Backspace, true, true }); // the repeat
    // Escape arrives on release, so its press and repeat deliver nothing.
    pPlatform->pushEvent(KeyChanged{ id, Key::Escape, true, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::Escape, true, true }); // the repeat of the held key
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(4, numCharLog);
    TEST_ASSERT_EQUAL_INT('\r', aCharLog[0]);
    TEST_ASSERT_EQUAL_INT('\r', aCharLog[1]);
    TEST_ASSERT_EQUAL_INT('\b', aCharLog[2]);
    TEST_ASSERT_EQUAL_INT('\b', aCharLog[3]);

    // The Escape release delivers its control character.
    pPlatform->pushEvent(KeyChanged{ id, Key::Escape, false, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(5, numCharLog);
    TEST_ASSERT_EQUAL_INT(0x1B, static_cast<unsigned char>(aCharLog[4]));

    // Key ups of the other text keys and other keys deliver nothing.
    numCharLog = 0;
    pPlatform->pushEvent(KeyChanged{ id, Key::Enter, false, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::KeypadEnter, false, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::Backspace, false, false });
    pPlatform->pushEvent(KeyChanged{ id, Key::A, true, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, numCharLog);
}

TEST(wkernelBabylon, OtherWindowEventsDeliverNoChars)
{
    const babylon::platform::WindowId id = pWindow->id() + 1;

    pPlatform->pushEvent(babylon::platform::TextInput{ id, "a" });
    pPlatform->pushEvent(babylon::platform::KeyChanged{ id, babylon::platform::Key::Enter, true, false });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(0, numCharLog);
}

TEST(wkernelBabylon, CallbackThatRemovesItselfGetsOneCharFromAMultiCharText)
{
    TEST_ASSERT_TRUE(wkernel_SetCharCallback(RemoveSelfOnChar) == RecordChar);

    pPlatform->pushEvent(babylon::platform::TextInput{ pWindow->id(), "abc" });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(1, numCharLog);
    TEST_ASSERT_EQUAL_INT('a', aCharLog[0]);

    // The callback is still gone after the pump.
    TEST_ASSERT_TRUE(wkernel_SetCharCallback(nullptr) == nullptr);
}

TEST(wkernelBabylon, BothEventLoopEntryPointsDeliverChars)
{
    const babylon::platform::WindowId id = pWindow->id();

    pPlatform->pushEvent(babylon::platform::TextInput{ id, "p" });
    TEST_ASSERT_EQUAL_INT(0, wkernel_PeekProcessEvents());
    TEST_ASSERT_EQUAL_INT(1, numCharLog);
    TEST_ASSERT_EQUAL_INT('p', aCharLog[0]);

    pPlatform->pushEvent(babylon::platform::TextInput{ id, "q" });
    TEST_ASSERT_EQUAL_INT(0, wkernel_ProcessEvents());
    TEST_ASSERT_EQUAL_INT(2, numCharLog);
    TEST_ASSERT_EQUAL_INT('q', aCharLog[1]);
}

TEST(wkernelBabylon, EnableTextInputDrivesTheGameWindowTextInput)
{
    TEST_ASSERT_FALSE(pWindow->textInput());

    TEST_ASSERT_EQUAL_INT(1, wkernel_EnableTextInput(1));
    TEST_ASSERT_TRUE(pWindow->textInput());

    TEST_ASSERT_EQUAL_INT(1, wkernel_EnableTextInput(0));
    TEST_ASSERT_FALSE(pWindow->textInput());
}

TEST_GROUP_RUNNER(wkernelBabylon)
{
    RUN_TEST_CASE(wkernelBabylon, PeekProcessEventsDeliversFocusChangesOldestFirstAndAnswersQuit);
    RUN_TEST_CASE(wkernelBabylon, GameWindowCloseAnswersQuitAndDeliversNoFocus);
    RUN_TEST_CASE(wkernelBabylon, OtherWindowCloseAndInputAnswerNoQuit);
    RUN_TEST_CASE(wkernelBabylon, ProcessEventsWakesOnTheFirstEvent);
    RUN_TEST_CASE(wkernelBabylon, ProcessEventsDeliversFocusLossThenRegainInOrder);
    RUN_TEST_CASE(wkernelBabylon, SetActivateCallbackReturnsThePreviousOne);
    RUN_TEST_CASE(wkernelBabylon, SetWindowSizeResizesTheGameWindowAndAnswersSuccess);
    RUN_TEST_CASE(wkernelBabylon, WindowStylesDriveTheGameWindowFullscreenMode);
    RUN_TEST_CASE(wkernelBabylon, IntroSkipCallbackTakesTheIntroWindowProcSkipKeys);
    RUN_TEST_CASE(wkernelBabylon, IntroSkipIgnoresTheReleaseOfAClickThatStartedBeforeTheIntro);
    RUN_TEST_CASE(wkernelBabylon, SetCharCallbackReturnsThePreviousOne);
    RUN_TEST_CASE(wkernelBabylon, TextInputDeliversLatin1CodePointsInOrder);
    RUN_TEST_CASE(wkernelBabylon, TextKeysDeliverTheirControlChars);
    RUN_TEST_CASE(wkernelBabylon, OtherWindowEventsDeliverNoChars);
    RUN_TEST_CASE(wkernelBabylon, CallbackThatRemovesItselfGetsOneCharFromAMultiCharText);
    RUN_TEST_CASE(wkernelBabylon, BothEventLoopEntryPointsDeliverChars);
    RUN_TEST_CASE(wkernelBabylon, EnableTextInputDrivesTheGameWindowTextInput);
}
