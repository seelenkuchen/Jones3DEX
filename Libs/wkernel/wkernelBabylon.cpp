// Added: the Babylon column's platform side of Libs/wkernel/wkernel.c (wkernel_Run, window
// creation and the window-proc dispatch stay Win32-only; wkernelNull.c is the Null column's
// answer to the same header). There is no Win32 message queue here: the events come from the
// Babylon platform of the std adapter context, drained through its one pump stdBabylonEvents_Pump.
// A recorded quit or game-window close is answered like the WM_QUIT of the Win32 loop, and the
// game window's recorded focus changes go to the activation callback wkernel_SetActivateCallback
// installs, the way the Win32 window procedure calls JonesMain_OnAppActivate. While the intro skip callback is installed
// (wkernel_SetIntroSkipCallback), the intro window procedure's skip keys go to it.
#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <variant>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/Keys.h>
#include <babylon/platform/Window.h>
#include <babylon/time/Clock.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>

#include <wkernel/wkernel.h>

namespace
{
    WKERNELACTIVATEPROC wkernelBabylon_pfActivate = nullptr;
    WKERNELSKIPPROC wkernelBabylon_pfIntroSkip     = nullptr;
    WKERNELCHARPROC wkernelBabylon_pfChar         = nullptr;
    bool wkernelBabylon_bIntroLeftPressed = false;

    // True when the frame's input holds a skip key of the Win32 intro window procedure: a press of Enter (VK_RETURN,
    // both Enter keys) or Escape, or a release of the left mouse button that was pressed after the skip callback
    // was installed. The click that started the intro from a menu must not skip it: its release arrives while the
    // callback is installed, but its press came before the intro, so only a release that follows a press seen here
    // counts.
    bool wkernelBabylon_IsIntroSkip(const babylon::input::InputState& rInput)
    {
        using babylon::platform::Key;
        return rInput.keyPressed(Key::Enter) || rInput.keyPressed(Key::KeypadEnter) || rInput.keyPressed(Key::Escape)
            || ( wkernelBabylon_bIntroLeftPressed
                 && rInput.mouseButtonReleased(babylon::platform::MouseButton::Left) );
    }

    // Hands every recorded focus change, oldest first, to the activation callback.
    void wkernelBabylon_DeliverFocusChanges()
    {
        while ( const std::optional<bool> bActive = stdBabylonEvents_TakeFocusChange() )
        {
            if ( wkernelBabylon_pfActivate )
            {
                wkernelBabylon_pfActivate(*bActive ? 1 : 0);
            }
        }
    }

    // Delivers one typed character to the installed callback, reading the pointer again so a callback
    // that removes itself gets no further characters. False when there is no callback any more.
    bool wkernelBabylon_DeliverChar(char chr)
    {
        WKERNELCHARPROC pfChar = wkernelBabylon_pfChar;
        if ( !pfChar )
        {
            return false;
        }

        pfChar(chr);
        return wkernelBabylon_pfChar != nullptr;
    }

    // Decodes the UTF-8 code point starting at rText[offset] and advances offset past it. Returns the
    // code point, or -1 for malformed input; a malformed byte is skipped one at a time, so the caller
    // always makes progress and never reads past rText.
    int wkernelBabylon_DecodeUtf8(const std::string& rText, std::size_t& rOffset)
    {
        auto byteAt = [&rText](std::size_t index) {
            return static_cast<unsigned char>(rText[index]);
        };

        const unsigned char b0 = byteAt(rOffset);
        if ( b0 < 0x80 )
        {
            ++rOffset;
            return b0;
        }

        std::size_t  numContinuation = 0;
        unsigned int codePoint        = 0;
        unsigned int minCodePoint     = 0;
        if ( b0 >= 0xC2 && b0 <= 0xDF )
        {
            numContinuation = 1;
            codePoint       = b0 & 0x1Fu;
            minCodePoint    = 0x80u;
        }
        else if ( b0 >= 0xE0 && b0 <= 0xEF )
        {
            numContinuation = 2;
            codePoint       = b0 & 0x0Fu;
            minCodePoint    = 0x800u;
        }
        else if ( b0 >= 0xF0 && b0 <= 0xF4 )
        {
            numContinuation = 3;
            codePoint       = b0 & 0x07u;
            minCodePoint    = 0x10000u;
        }
        else
        {
            ++rOffset;
            return -1;
        }

        // Not enough bytes left for the continuation bytes: skip the lead and let the rest be tried.
        if ( rOffset + numContinuation >= rText.size() )
        {
            ++rOffset;
            return -1;
        }

        for ( std::size_t i = 1; i <= numContinuation; ++i )
        {
            const unsigned char b = byteAt(rOffset + i);
            if ( (b & 0xC0u) != 0x80u )
            {
                ++rOffset;
                return -1;
            }

            codePoint = (codePoint << 6) | (b & 0x3Fu);
        }

        rOffset += numContinuation + 1;

        // Reject overlong encodings, UTF-16 surrogates and anything above U+10FFFF.
        if ( codePoint < minCodePoint || codePoint > 0x10FFFFu
          || (codePoint >= 0xD800u && codePoint <= 0xDFFFu) )
        {
            return -1;
        }

        return static_cast<int>(codePoint);
    }

    // Hands the code points of rText that fit the game's Latin-1 string encoding (U+0020..U+00FF) to
    // the char callback, in order. Code points above U+00FF and malformed bytes deliver nothing.
    void wkernelBabylon_DeliverText(const std::string& rText)
    {
        std::size_t offset = 0;
        while ( offset < rText.size() )
        {
            const int codePoint = wkernelBabylon_DecodeUtf8(rText, offset);
            if ( codePoint >= 0x20 && codePoint <= 0xFF )
            {
                if ( !wkernelBabylon_DeliverChar(static_cast<char>(codePoint)) )
                {
                    return;
                }
            }
        }
    }

    // Hands the last pump's game-window text and text keys to the char callback, in queue order, the
    // way the Win32 window procedure turned WM_CHAR into JonesMain_OnChar. Enter, keypad Enter and
    // Backspace arrive on their key-down (repeats included); Escape arrives on its key release, so it
    // is no longer held when the game reads its keys again. Events of other windows deliver nothing.
    void wkernelBabylon_DeliverChars()
    {
        StdBabylonContext* pContext = stdBabylon_GetContext();
        if ( !pContext || !pContext->pWindow )
        {
            return;
        }

        const babylon::platform::WindowId windowId = pContext->pWindow->id();
        for ( const babylon::platform::Event& rEvent : stdBabylonEvents_LastEvents() )
        {
            // A callback that removed itself ends the delivery for this pump.
            if ( !wkernelBabylon_pfChar )
            {
                return;
            }

            if ( const auto* pText = std::get_if<babylon::platform::TextInput>(&rEvent) )
            {
                if ( pText->window == windowId )
                {
                    wkernelBabylon_DeliverText(pText->text);
                }
            }
            else if ( const auto* pKey = std::get_if<babylon::platform::KeyChanged>(&rEvent) )
            {
                if ( pKey->window != windowId )
                {
                    continue;
                }

                using babylon::platform::Key;
                char chr = 0;
                switch ( pKey->key )
                {
                    case Key::Enter:
                    case Key::KeypadEnter:
                    case Key::Backspace:
                        if ( !pKey->down )
                        {
                            continue;
                        }

                        chr = pKey->key == Key::Backspace ? '\b' : '\r';
                        break;
                    case Key::Escape:
                        // The release, so the key is no longer held when the game reads its keys again.
                        if ( pKey->down || pKey->repeat )
                        {
                            continue;
                        }

                        chr = static_cast<char>(0x1B);
                        break;
                    default:
                        continue;
                }

                if ( chr != 0 )
                {
                    wkernelBabylon_DeliverChar(chr);
                }
            }
        }
    }
}

extern "C" {

int wkernel_PeekProcessEvents(void)
{
    // While the intro plays nothing else reads the input (stdControl starts its frames in the game loop), so the
    // pump's input state starts a frame here and the skip test sees only this pump's presses.
    babylon::input::InputState& rInput = stdBabylonEvents_InputState();
    if ( wkernelBabylon_pfIntroSkip )
    {
        rInput.beginFrame();
    }

    stdBabylonEvents_Pump();
    wkernelBabylon_DeliverFocusChanges();
    wkernelBabylon_DeliverChars();

    if ( wkernelBabylon_pfIntroSkip )
    {
        if ( rInput.mouseButtonPressed(babylon::platform::MouseButton::Left) )
        {
            wkernelBabylon_bIntroLeftPressed = true;
        }

        if ( wkernelBabylon_IsIntroSkip(rInput) )
        {
            wkernelBabylon_pfIntroSkip();

            if ( rInput.mouseButtonReleased(babylon::platform::MouseButton::Left) )
            {
                wkernelBabylon_bIntroLeftPressed = false;
            }
        }
    }

    // 1 is the WM_QUIT answer of the Win32 version; the game ends its loop on it.
    return stdBabylonEvents_TakeQuitRequest() ? 1 : 0;
}

int wkernel_ProcessEvents(void)
{
    StdBabylonContext& rContext = stdBabylon_RequireContext("wkernel_ProcessEvents");

    // The Win32 version blocks in GetMessage until a message arrives; the game uses this entry
    // while it is deactivated, so waiting for the next event is the contract here too.
    for ( ;; )
    {
        if ( stdBabylonEvents_Pump() != 0 )
        {
            wkernelBabylon_DeliverFocusChanges();
            wkernelBabylon_DeliverChars();
            return stdBabylonEvents_TakeQuitRequest() ? 1 : 0;
        }

        rContext.pClock->sleepFor(std::chrono::milliseconds(10));
    }
}

// Returns 1, the SetWindowPos BOOL success value the Win32 version returns; callers do not check
// the result, but the contract keeps the success answer.
int J3DAPI wkernel_SetWindowSize(int width, int height)
{
    StdBabylonContext* pContext = stdBabylon_GetContext();
    if ( pContext && pContext->pWindow && !pContext->pWindow->fullscreen() )
    {
        // Desktop fullscreen belongs to the display: the window is its size, so there is nothing to
        // resize there (the Win32 style was a borderless popup, not the display mode). The resize
        // answer is otherwise ignored, as the Win32 callers do not check it either.
        static_cast<void>(pContext->pWindow->resize(babylon::platform::Size{ width, height }));
    }

    return 1;
}

void wkernel_SetWindowedStyle(void)
{
    // The Win32 styles were WS_OVERLAPPEDWINDOW and WS_POPUP; Babylon's window has one display
    // mode, so leaving fullscreen is the windowed style. A refusal changes nothing, like a failed
    // SetWindowLong.
    StdBabylonContext* pContext = stdBabylon_GetContext();
    if ( pContext && pContext->pWindow )
    {
        static_cast<void>(pContext->pWindow->setFullscreen(false));
    }
}

void wkernel_SetFullscreenStyle(void)
{
    // Desktop/borderless fullscreen on the window's display, the WS_POPUP style's answer here.
    StdBabylonContext* pContext = stdBabylon_GetContext();
    if ( pContext && pContext->pWindow )
    {
        static_cast<void>(pContext->pWindow->setFullscreen(true));
    }
}

WKERNELACTIVATEPROC J3DAPI wkernel_SetActivateCallback(WKERNELACTIVATEPROC pfProc)
{
    WKERNELACTIVATEPROC pfCurProc = wkernelBabylon_pfActivate;
    wkernelBabylon_pfActivate = pfProc;
    return pfCurProc;
}

WKERNELSKIPPROC J3DAPI wkernel_SetIntroSkipCallback(WKERNELSKIPPROC pfProc)
{
    WKERNELSKIPPROC pfCurProc = wkernelBabylon_pfIntroSkip;
    wkernelBabylon_pfIntroSkip = pfProc;
    wkernelBabylon_bIntroLeftPressed = false;
    return pfCurProc;
}

WKERNELCHARPROC J3DAPI wkernel_SetCharCallback(WKERNELCHARPROC pfProc)
{
    WKERNELCHARPROC pfCurProc = wkernelBabylon_pfChar;
    wkernelBabylon_pfChar = pfProc;
    return pfCurProc;
}

int J3DAPI wkernel_EnableTextInput(int bEnable)
{
    StdBabylonContext* pContext = stdBabylon_GetContext();
    if ( !pContext || !pContext->pWindow )
    {
        return 0;
    }

    return pContext->pWindow->setTextInput(bEnable != 0) ? 1 : 0;
}

// Added: clears the stored callbacks, here only the char callback the game installs.
void wkernel_ResetGlobals(void)
{
    wkernelBabylon_pfChar = nullptr;
}

} // extern "C"
