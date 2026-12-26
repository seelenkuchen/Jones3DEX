// Added: Unity Fixture suite for the Babylon column's mouse capture decision. It drives the real
// stdControlNull.c and stdBabylonEvents.cpp through the Null platform window, whose relativeMouse()
// records the mode, and through a counting/refusing Window for the setter call checks.
#include <unity_fixture.h>

#include <memory>
#include <string>
#include <string_view>

#include <babylon/cvars/Registry.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/NullPlatform.h>
#include <babylon/platform/Platform.h>
#include <babylon/platform/Window.h>
#include <babylon/time/NullClock.h>

#include <j3dcore/Tests/j3dTest.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>
#include <std/Babylon/stdBabylonMouseCapture.h>
#include <std/General/stdControl.h>
#include <std/General/std.h>
#include <std/Null/stdControlNull.h>

TEST_GROUP(stdBabylonMouseCapture);

// std_g_pHS is defined once for the stdBabylonTests executable by stdControlBabylonTest.cpp;
// stdControlNull.c's STD_ASSERTREL needs it pointed at the J3DTest services.
extern "C" tHostServices* std_g_pHS;

namespace
{
    babylon::time::NullClock* pClock        = nullptr;
    babylon::time::NullClock* pVirtualClock = nullptr;
    babylon::platform::NullPlatform* pPlatform = nullptr;
    std::unique_ptr<babylon::platform::Window> pWindow;
    babylon::cvars::Registry  cvars;
    StdBabylonContext         context;

    // A window that records how often the capture asks for a mode change and can refuse it, the
    // way a backend that cannot hide the cursor does.
    class TestWindow final : public babylon::platform::Window
    {
    public:
        explicit TestWindow(babylon::platform::WindowId id) : m_id(id)
        {
        }

        void setTitle(std::string_view title) override
        {
            m_title.assign(title);
        }

        std::string title() const override
        {
            return m_title;
        }

        babylon::platform::Size size() const override
        {
            return m_size;
        }

        babylon::platform::Size desktopSize() const override
        {
            return babylon::platform::Size{ 0, 0 };
        }

        bool setFullscreen(bool enabled) override
        {
            m_fullscreen = enabled;
            return true;
        }

        bool fullscreen() const override
        {
            return m_fullscreen;
        }

        babylon::platform::WindowId id() const override
        {
            return m_id;
        }

        bool setRelativeMouse(bool enabled) override
        {
            ++relativeMouseCalls;
            if ( refuseRelativeMouse )
            {
                return false;
            }
            m_relativeMouse = enabled;
            return true;
        }

        bool relativeMouse() const override
        {
            return m_relativeMouse;
        }

        bool setTextInput(bool enabled) override
        {
            m_textInput = enabled;
            return true;
        }

        bool textInput() const override
        {
            return m_textInput;
        }

        int  relativeMouseCalls = 0;
        bool refuseRelativeMouse = false;

    private:
        bool doResize(babylon::platform::Size size) override
        {
            m_size = size;
            return true;
        }

        std::string m_title;
        babylon::platform::Size m_size{ 640, 480 };
        babylon::platform::WindowId m_id;
        bool m_fullscreen = false;
        bool m_relativeMouse = false;
        bool m_textInput = false;
    };

    std::unique_ptr<TestWindow> pTestWindow;

    // Swaps the context's window for the counting window; teardown restores and resets it.
    TestWindow& UseTestWindow(bool bRefuse)
    {
        pTestWindow = std::make_unique<TestWindow>(97);
        pTestWindow->refuseRelativeMouse = bRefuse;
        context.pWindow = pTestWindow.get();
        stdBabylonMouseCapture_Reset();
        return *pTestWindow;
    }

    void PushEvent(const babylon::platform::Event& event)
    {
        pPlatform->pushEvent(event);
    }

    // Plays one rendered gameplay frame's controls read.
    void ReadGameplayFrame()
    {
        stdControl_ReadControls();
    }
}

TEST_SETUP(stdBabylonMouseCapture)
{
    J3DTest_Startup();
    std_g_pHS = J3DTest_GetHostServices();

    pClock        = new babylon::time::NullClock();
    pVirtualClock = new babylon::time::NullClock();
    pPlatform     = new babylon::platform::NullPlatform();
    pWindow       = pPlatform->createWindow({ "stdBabylonMouseCapture test", { 640, 480 }, false });
    TEST_ASSERT_NOT_NULL(pWindow.get());

    context = StdBabylonContext{};
    context.pClock          = pClock;
    context.pVirtualClock   = pVirtualClock;
    context.pFileSystem     = nullptr;
    context.pPlatform       = pPlatform;
    context.pScriptPlatform = nullptr;
    context.pWindow         = pWindow.get();
    context.pCvars          = &cvars;
    context.pRenderDevice   = nullptr;
    context.pAudioDevice    = nullptr;
    stdBabylon_SetContext(&context);

    stdBabylonEvents_ResetForTest();
    stdBabylonMouseCapture_Reset();

    stdControl_Shutdown();
    stdControl_Reset();
    TEST_ASSERT_EQUAL_INT(0, stdControl_Startup(0));
    TEST_ASSERT_EQUAL_INT(0, stdControl_Open());
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)STDCONTROL_AID_MOUSE_X));
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)STDCONTROL_AID_MOUSE_Y));
}

TEST_TEAR_DOWN(stdBabylonMouseCapture)
{
    stdControl_Close();
    stdControl_Shutdown();
    stdControl_Reset();
    stdBabylonEvents_ResetForTest();
    stdBabylonMouseCapture_Reset();

    context.pWindow = pWindow.get();
    pTestWindow.reset();
    stdBabylon_SetContext(nullptr);

    pWindow.reset();
    delete pPlatform;
    delete pVirtualClock;
    delete pClock;
    pPlatform     = nullptr;
    pVirtualClock = nullptr;
    pClock        = nullptr;
    std_g_pHS     = nullptr;
    J3DTest_Shutdown();
}

TEST(stdBabylonMouseCapture, CaptureOnInGameplayOffInMenuAndOnAfterIt)
{
    stdControl_EnableMouse(1);
    ReadGameplayFrame();
    TEST_ASSERT_TRUE(pWindow->relativeMouse());

    // A modal screen frees the pointer before its loop runs.
    stdBabylonMouseCapture_EnterModal();
    TEST_ASSERT_FALSE(pWindow->relativeMouse());

    // Closing the menu alone does not capture: play continues with the next gameplay read.
    stdBabylonMouseCapture_LeaveModal();
    TEST_ASSERT_FALSE(pWindow->relativeMouse());
    ReadGameplayFrame();
    TEST_ASSERT_TRUE(pWindow->relativeMouse());
}

TEST(stdBabylonMouseCapture, NestedMenusReleaseOnceAndCaptureAfterTheLastCloses)
{
    stdControl_EnableMouse(1);
    ReadGameplayFrame();
    TEST_ASSERT_TRUE(pWindow->relativeMouse());

    stdBabylonMouseCapture_EnterModal();
    stdBabylonMouseCapture_EnterModal();
    TEST_ASSERT_FALSE(pWindow->relativeMouse());

    // A gameplay read while an outer modal screen is still open stays free.
    stdBabylonMouseCapture_LeaveModal();
    ReadGameplayFrame();
    TEST_ASSERT_FALSE(pWindow->relativeMouse());

    stdBabylonMouseCapture_LeaveModal();
    ReadGameplayFrame();
    TEST_ASSERT_TRUE(pWindow->relativeMouse());
}

TEST(stdBabylonMouseCapture, FocusLossReleasesAndFocusReturnCaptures)
{
    stdControl_EnableMouse(1);
    ReadGameplayFrame();
    TEST_ASSERT_TRUE(pWindow->relativeMouse());

    PushEvent(babylon::platform::WindowFocusChanged{ pWindow->id(), false });
    stdBabylonEvents_Pump();
    TEST_ASSERT_FALSE(pWindow->relativeMouse());

    PushEvent(babylon::platform::WindowFocusChanged{ pWindow->id(), true });
    stdBabylonEvents_Pump();
    TEST_ASSERT_TRUE(pWindow->relativeMouse());
}

TEST(stdBabylonMouseCapture, TurningTheMouseOffReleasesAndOnCaptures)
{
    stdControl_EnableMouse(1);
    ReadGameplayFrame();
    TEST_ASSERT_TRUE(pWindow->relativeMouse());

    stdControl_EnableMouse(0);
    TEST_ASSERT_FALSE(pWindow->relativeMouse());
    ReadGameplayFrame();
    TEST_ASSERT_FALSE(pWindow->relativeMouse());

    stdControl_EnableMouse(1);
    TEST_ASSERT_TRUE(pWindow->relativeMouse());
}

TEST(stdBabylonMouseCapture, DeactivatingControlsReleasesAndReactivatingCaptures)
{
    stdControl_EnableMouse(1);
    ReadGameplayFrame();
    TEST_ASSERT_TRUE(pWindow->relativeMouse());

    stdControl_SetActivation(0);
    TEST_ASSERT_FALSE(pWindow->relativeMouse());
    ReadGameplayFrame();
    TEST_ASSERT_FALSE(pWindow->relativeMouse());

    stdControl_SetActivation(1);
    TEST_ASSERT_TRUE(pWindow->relativeMouse());
}

TEST(stdBabylonMouseCapture, SetterIsCalledOnlyOnChanges)
{
    TestWindow& rWindow = UseTestWindow(false);
    stdControl_EnableMouse(1);
    TEST_ASSERT_EQUAL_INT(0, rWindow.relativeMouseCalls);

    ReadGameplayFrame();
    ReadGameplayFrame();
    ReadGameplayFrame();
    TEST_ASSERT_EQUAL_INT(1, rWindow.relativeMouseCalls);
    TEST_ASSERT_TRUE(rWindow.relativeMouse());

    stdBabylonMouseCapture_EnterModal();
    stdBabylonMouseCapture_EnterModal();
    TEST_ASSERT_EQUAL_INT(2, rWindow.relativeMouseCalls);
    TEST_ASSERT_FALSE(rWindow.relativeMouse());

    stdBabylonMouseCapture_LeaveModal();
    ReadGameplayFrame();
    TEST_ASSERT_EQUAL_INT(2, rWindow.relativeMouseCalls);

    stdBabylonMouseCapture_LeaveModal();
    ReadGameplayFrame();
    ReadGameplayFrame();
    TEST_ASSERT_EQUAL_INT(3, rWindow.relativeMouseCalls);
    TEST_ASSERT_TRUE(rWindow.relativeMouse());
}

TEST(stdBabylonMouseCapture, RefusingWindowIsAskedOnceNotEveryFrame)
{
    TestWindow& rWindow = UseTestWindow(true);
    stdControl_EnableMouse(1);

    ReadGameplayFrame();
    ReadGameplayFrame();
    ReadGameplayFrame();
    TEST_ASSERT_EQUAL_INT(1, rWindow.relativeMouseCalls);
    TEST_ASSERT_FALSE(rWindow.relativeMouse());

    // A real state change lets the refusal clear, so a later capture asks once again.
    stdBabylonMouseCapture_EnterModal();
    stdBabylonMouseCapture_LeaveModal();
    ReadGameplayFrame();
    ReadGameplayFrame();
    TEST_ASSERT_EQUAL_INT(2, rWindow.relativeMouseCalls);
    TEST_ASSERT_FALSE(rWindow.relativeMouse());
}

TEST(stdBabylonMouseCapture, FirstReadAfterMenuHasNoMouseMotionJump)
{
    stdControl_EnableMouse(1);
    ReadGameplayFrame();
    TEST_ASSERT_TRUE(pWindow->relativeMouse());

    // Motion while a menu is open accumulates in the shared input state, which also carries the
    // absolute pointer position the menus use.
    stdBabylonMouseCapture_EnterModal();
    PushEvent(babylon::platform::MouseMoved{ pWindow->id(), 100.0f, 50.0f, 30.0f, -20.0f });
    stdBabylonEvents_Pump();
    PushEvent(babylon::platform::MouseMoved{ pWindow->id(), 120.0f, 70.0f, 40.0f, 10.0f });
    stdBabylonEvents_Pump();

    stdBabylonMouseCapture_LeaveModal();
    TEST_ASSERT_EQUAL_FLOAT(120.0f, stdBabylonEvents_InputState().mouseX());
    TEST_ASSERT_EQUAL_FLOAT(70.0f, stdBabylonEvents_InputState().mouseY());

    // The first gameplay read captures the pointer again and drops the menu motion.
    ReadGameplayFrame();
    TEST_ASSERT_TRUE(pWindow->relativeMouse());
    TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(STDCONTROL_AID_MOUSE_X));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(STDCONTROL_AID_MOUSE_Y));

    // The pointer position menus use is not reset by the release or the discarded motion.
    TEST_ASSERT_EQUAL_FLOAT(120.0f, stdBabylonEvents_InputState().mouseX());
    TEST_ASSERT_EQUAL_FLOAT(70.0f, stdBabylonEvents_InputState().mouseY());

    // Motion after the capture is on reaches the camera axes as before.
    PushEvent(babylon::platform::MouseMoved{ pWindow->id(), 130.0f, 75.0f, 10.0f, 5.0f });
    ReadGameplayFrame();
    TEST_ASSERT_EQUAL_FLOAT(10.0f / 250.0f, stdControl_ReadAxis(STDCONTROL_AID_MOUSE_X));
    TEST_ASSERT_EQUAL_FLOAT(5.0f / 200.0f, stdControl_ReadAxis(STDCONTROL_AID_MOUSE_Y));
}

TEST_GROUP_RUNNER(stdBabylonMouseCapture)
{
    RUN_TEST_CASE(stdBabylonMouseCapture, CaptureOnInGameplayOffInMenuAndOnAfterIt);
    RUN_TEST_CASE(stdBabylonMouseCapture, NestedMenusReleaseOnceAndCaptureAfterTheLastCloses);
    RUN_TEST_CASE(stdBabylonMouseCapture, FocusLossReleasesAndFocusReturnCaptures);
    RUN_TEST_CASE(stdBabylonMouseCapture, TurningTheMouseOffReleasesAndOnCaptures);
    RUN_TEST_CASE(stdBabylonMouseCapture, DeactivatingControlsReleasesAndReactivatingCaptures);
    RUN_TEST_CASE(stdBabylonMouseCapture, SetterIsCalledOnlyOnChanges);
    RUN_TEST_CASE(stdBabylonMouseCapture, RefusingWindowIsAskedOnceNotEveryFrame);
    RUN_TEST_CASE(stdBabylonMouseCapture, FirstReadAfterMenuHasNoMouseMotionJump);
}
