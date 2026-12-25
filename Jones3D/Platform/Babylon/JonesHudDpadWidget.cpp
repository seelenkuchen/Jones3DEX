// Added: the D-pad display's HUD widget; see JonesHudDpadWidget.h. The snapshot and fade live in
// JonesHudDpad.c; this widget maps the bound actions to the D-pad directions, makes the round
// shapes and item silhouettes at the drawn pixel size and draws them through the overlay painter.
#include <Jones3D/Platform/Babylon/JonesHudDpadWidget.h>

#include <Jones3D/Display/JonesHudDpad.h>
#include <Jones3D/Display/JonesHudIconImage.h>
#include <Jones3D/Display/JonesHudIcons.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesHudShapes.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiContext.h>

#include <sith/Devices/sithControl.h>
#include <sith/types.h>

#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/stdControl.h>

#include <babylon/image/Image.h>
#include <babylon/input/InputState.h>
#include <babylon/platform/Keys.h>
#include <babylon/ui/Types.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace
{
    constexpr float kJonesHudDpadCanvasHeight = 480.0f;
    constexpr float kJonesHudDpadCenterX       = 90.0f;
    constexpr float kJonesHudDpadCenterY       = 397.0f;
    constexpr float kJonesHudDpadArmDistance   = 41.3f;
    constexpr float kJonesHudDpadMiddleRadius  = 20.7f;
    constexpr float kJonesHudDpadOuterRadius   = 16.7f;
    constexpr float kJonesHudDpadMiddleIcon    = 35.0f;
    constexpr float kJonesHudDpadOuterIcon     = 26.0f;
    constexpr float kJonesHudDpadRingWidth     = 0.7f;
    constexpr float kJonesHudDpadLighterRing   = 1.4f;
    constexpr float kJonesHudDpadCountOffset   = 15.0f;

    const babylon::ui::Color kJonesHudDpadDiscTint{ 0.0f, 0.0f, 0.0f, 0.5f };
    const babylon::ui::Color kJonesHudDpadRingTint{ 243.0f / 255.0f, 234.0f / 255.0f,
        214.0f / 255.0f, 0.35f };
    const babylon::ui::Color kJonesHudDpadLighterRingTint{ 224.0f / 255.0f, 176.0f / 255.0f,
        80.0f / 255.0f, 1.0f };
    const babylon::ui::Color kJonesHudDpadSilhouetteTint{ 242.0f / 255.0f, 234.0f / 255.0f,
        215.0f / 255.0f, 1.0f };

    constexpr int kJonesHudDpadSlotMiddle = 0;
    constexpr int kJonesHudDpadSlotUp     = 1;
    constexpr int kJonesHudDpadSlotRight  = 2;
    constexpr int kJonesHudDpadSlotDown   = 3;
    constexpr int kJonesHudDpadSlotLeft   = 4;
    constexpr int kJonesHudDpadNumSlots   = 5;

    constexpr int kJonesHudDpadActionLighter  = 0;
    constexpr int kJonesHudDpadActionHealth   = 1;
    constexpr int kJonesHudDpadActionPrevious = 2;
    constexpr int kJonesHudDpadActionNext     = 3;

    // The inventory ids the icon maker produces, used to tell a finished set from the first frames
    // before one exists.
    constexpr int kJonesHudDpadIconIds[] = {
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 38, 39, 48, 49,
    };

    struct JonesHudDpadWidgetSlotDraw
    {
        int slot = kJonesHudDpadSlotMiddle;
        int action = -1;
        const JonesHudDpadSlot* pSlot = nullptr;
        float centerX = 0.0f;
        float centerY = 0.0f;
        float radius = 0.0f;
        uint32_t pixelSize = 0;
        uint32_t iconPixelSize = 0;
        babylon::ui::Rect slotRect;
        babylon::ui::Rect iconRect;
    };

    struct JonesHudDpadWidgetIconCache
    {
        babylon::ui::ImageId image = 0;
        int inventoryId = 0;
        uint32_t pixelSize = 0;
        uint32_t generation = 0;
        bool bShowName = false;
    };

    struct JonesHudDpadWidgetImages
    {
        float shapeScale = 0.0f;
        babylon::ui::ImageId discMiddle = 0;
        babylon::ui::ImageId discOuter = 0;
        babylon::ui::ImageId ringMiddle = 0;
        babylon::ui::ImageId ringMiddleHot = 0;
        babylon::ui::ImageId ringOuter = 0;
        babylon::ui::ImageId ringOuterHot = 0;
        JonesHudDpadWidgetIconCache icons[kJonesHudDpadNumSlots];
    };

    JonesHudDpadWidgetImages g_images;
    std::uint8_t g_prevDpadMask = 0;
    std::size_t g_imagesMade = 0;
    std::size_t g_imagesReleased = 0;

#ifdef J3D_TEST
    const JonesControlsScheme* g_pSchemeForTest = nullptr;
#endif

    const JonesControlsScheme* JonesHudDpadWidget_ActiveScheme(void)
    {
#ifdef J3D_TEST
        if ( g_pSchemeForTest )
        {
            return g_pSchemeForTest;
        }
#endif
        return JonesControlSchemes_GetActiveScheme();
    }

    const char* JonesHudDpadWidget_ItemNameKey(int inventoryId)
    {
        switch ( inventoryId )
        {
            case SITHWEAPON_FISTS:      return "JONES_STR_INV_FISTS";
            case SITHWEAPON_WHIP:       return "JONES_STR_INV_WHIP";
            case SITHWEAPON_PISTOL:     return "JONES_STR_INV_REVOLVER";
            case SITHWEAPON_TOKAREV:    return "JONES_STR_INV_TOKEREV";
            case SITHWEAPON_MAUSER:     return "JONES_STR_INV_MAUSER";
            case SITHWEAPON_SIMONOV:    return "JONES_STR_INV_SIMONOV";
            case SITHWEAPON_MACHETE:    return "JONES_STR_INV_MACHETE";
            case SITHWEAPON_SUBMACHINE: return "JONES_STR_INV_PPSH41";
            case SITHWEAPON_SHOTGUN:    return "JONES_STR_INV_TOZ34";
            case SITHWEAPON_GRENADE:    return "JONES_STR_INV_GRENADE";
            case SITHWEAPON_SATCHEL:    return "JONES_STR_INV_SATCHEL";
            case SITHWEAPON_BAZOOKA:    return "JONES_STR_INV_BAZOOKA";
            case SITHWEAPON_ZIPPO:      return "JONES_STR_INV_LIGHTER";
            case 49:                    return "JONES_STR_INV_MEDICINE";
            case 48:                    return "JONES_STR_INV_1STAID";
            case 39:                    return "JONES_STR_INV_HERBSML";
            case 38:                    return "JONES_STR_INV_HERBLARGE";
            default:                    return nullptr;
        }
    }

    int JonesHudDpadWidget_DpadDirection(std::size_t controlId)
    {
        if ( controlId == STDCONTROL_JOYSTICK_GETPOVUP(0, 0) )
        {
            return 1;
        }
        if ( controlId == STDCONTROL_JOYSTICK_GETPOVRIGHT(0, 0) )
        {
            return 2;
        }
        if ( controlId == STDCONTROL_JOYSTICK_GETPOVDOWN(0, 0) )
        {
            return 3;
        }
        if ( controlId == STDCONTROL_JOYSTICK_GETPOVLEFT(0, 0) )
        {
            return 4;
        }
        return 0;
    }

    void JonesHudDpadWidget_ResolveActions(int aDirectionActions[4])
    {
        for ( int i = 0; i < 4; ++i )
        {
            aDirectionActions[i] = -1;
        }

        const JonesControlsScheme* pScheme = JonesHudDpadWidget_ActiveScheme();
        if ( !pScheme )
        {
            return;
        }

        const JonesControlActions aActions[4] = {
            JONESCONTROL_ACTION_TOGGLELIGHT,
            JONESCONTROL_ACTION_HEALTH,
            JONESCONTROL_ACTION_PREVWEAPON,
            JONESCONTROL_ACTION_NEXTWEAPON,
        };
        for ( int action = 0; action < 4; ++action )
        {
            std::size_t controlId = 0;
            if ( !JonesUiButtonLayout_GetDeviceBinding(*pScheme, aActions[action],
                    JonesUiButtonLayoutDevice::Controller, controlId) )
            {
                continue;
            }

            const int direction = JonesHudDpadWidget_DpadDirection(controlId);
            if ( direction > 0 && aDirectionActions[direction - 1] < 0 )
            {
                aDirectionActions[direction - 1] = action;
            }
        }
    }

    float JonesHudDpadWidget_NormalizeScale(float pixelScale)
    {
        if ( pixelScale > 0.0f && std::isfinite(pixelScale) )
        {
            return pixelScale;
        }
        return 1.0f;
    }

    uint32_t JonesHudDpadWidget_PixelSize(float canvasSize, float pixelScale)
    {
        const long pixels = std::lround(static_cast<double>(canvasSize) * pixelScale);
        return pixels > 0 ? static_cast<uint32_t>(pixels) : 1u;
    }

    babylon::ui::Rect JonesHudDpadWidget_PixelRect(float centerX, float centerY,
        uint32_t pixelSize, float pixelScale)
    {
        const long x = std::lround(static_cast<double>(centerX) * pixelScale
            - static_cast<double>(pixelSize) * 0.5);
        const long y = std::lround(static_cast<double>(centerY) * pixelScale
            - static_cast<double>(pixelSize) * 0.5);
        return babylon::ui::Rect{
            static_cast<float>(x) / pixelScale,
            static_cast<float>(y) / pixelScale,
            static_cast<float>(pixelSize) / pixelScale,
            static_cast<float>(pixelSize) / pixelScale,
        };
    }

    const JonesHudDpadSlot* JonesHudDpadWidget_ActionSlot(const JonesHudDpadState* pState,
        int action)
    {
        switch ( action )
        {
            case kJonesHudDpadActionLighter:  return &pState->lighter;
            case kJonesHudDpadActionHealth:   return &pState->health;
            case kJonesHudDpadActionPrevious: return &pState->previousWeapon;
            case kJonesHudDpadActionNext:     return &pState->nextWeapon;
            default:                          return &pState->weaponInHand;
        }
    }

    bool JonesHudDpadWidget_BuildSlots(float canvasWidth, float pixelScale,
        const JonesHudDpadState* pState, JonesHudDpadWidgetSlotDraw* pOut, std::size_t maxSlots,
        std::size_t& rNumSlots)
    {
        rNumSlots = 0;
        if ( !pState || !pOut || maxSlots == 0u )
        {
            return false;
        }

        int aDirectionActions[4];
        JonesHudDpadWidget_ResolveActions(aDirectionActions);
        bool bAnyDirection = false;
        for ( int i = 0; i < 4; ++i )
        {
            if ( aDirectionActions[i] >= 0 )
            {
                bAnyDirection = true;
            }
        }
        if ( !bAnyDirection )
        {
            return false;
        }

        pixelScale = JonesHudDpadWidget_NormalizeScale(pixelScale);
        const float centerX = canvasWidth - kJonesHudDpadCenterX;
        const float centerY = kJonesHudDpadCenterY;

        auto addSlot = [&](int slot, int action, float x, float y, float radius, float iconSize)
        {
            if ( rNumSlots >= maxSlots )
            {
                return;
            }
            JonesHudDpadWidgetSlotDraw& draw = pOut[rNumSlots++];
            draw.slot = slot;
            draw.action = action;
            draw.pSlot = JonesHudDpadWidget_ActionSlot(pState, action);
            draw.centerX = x;
            draw.centerY = y;
            draw.radius = radius;
            draw.pixelSize = JonesHudDpadWidget_PixelSize(radius * 2.0f, pixelScale);
            draw.iconPixelSize = JonesHudDpadWidget_PixelSize(iconSize, pixelScale);
            draw.slotRect = JonesHudDpadWidget_PixelRect(x, y, draw.pixelSize, pixelScale);
            draw.iconRect = JonesHudDpadWidget_PixelRect(x, y, draw.iconPixelSize, pixelScale);
        };

        addSlot(kJonesHudDpadSlotMiddle, -1, centerX, centerY, kJonesHudDpadMiddleRadius,
            kJonesHudDpadMiddleIcon);

        const float aX[4] = {
            centerX,
            centerX + kJonesHudDpadArmDistance,
            centerX,
            centerX - kJonesHudDpadArmDistance,
        };
        const float aY[4] = {
            centerY - kJonesHudDpadArmDistance,
            centerY,
            centerY + kJonesHudDpadArmDistance,
            centerY,
        };
        for ( int direction = 0; direction < 4; ++direction )
        {
            if ( aDirectionActions[direction] < 0 )
            {
                continue;
            }
            addSlot(direction + 1, aDirectionActions[direction], aX[direction], aY[direction],
                kJonesHudDpadOuterRadius, kJonesHudDpadOuterIcon);
        }
        return rNumSlots > 1u;
    }

    babylon::ui::ImageId JonesHudDpadWidget_AddImage(babylon::uirender::RenderPainter& painter,
        const babylon::image::Image& image)
    {
        const babylon::ui::ImageId id = painter.addImage(image);
        if ( id != 0 )
        {
            ++g_imagesMade;
        }
        return id;
    }

    void JonesHudDpadWidget_ReleaseImage(babylon::uirender::RenderPainter& painter,
        babylon::ui::ImageId& image)
    {
        if ( image != 0 )
        {
            painter.releaseImage(image);
            ++g_imagesReleased;
            image = 0;
        }
    }

    void JonesHudDpadWidget_EnsureShapes(babylon::uirender::RenderPainter& painter,
        float pixelScale)
    {
        if ( g_images.shapeScale == pixelScale )
        {
            return;
        }

        JonesHudDpadWidget_ReleaseImage(painter, g_images.discMiddle);
        JonesHudDpadWidget_ReleaseImage(painter, g_images.discOuter);
        JonesHudDpadWidget_ReleaseImage(painter, g_images.ringMiddle);
        JonesHudDpadWidget_ReleaseImage(painter, g_images.ringMiddleHot);
        JonesHudDpadWidget_ReleaseImage(painter, g_images.ringOuter);
        JonesHudDpadWidget_ReleaseImage(painter, g_images.ringOuterHot);

        const std::uint32_t middlePixelSize =
            JonesHudDpadWidget_PixelSize(kJonesHudDpadMiddleRadius * 2.0f, pixelScale);
        const std::uint32_t outerPixelSize =
            JonesHudDpadWidget_PixelSize(kJonesHudDpadOuterRadius * 2.0f, pixelScale);
        const float normalWidth = kJonesHudDpadRingWidth * pixelScale;
        const float lighterWidth = kJonesHudDpadLighterRing * pixelScale;

        g_images.discMiddle = JonesHudDpadWidget_AddImage(painter,
            JonesHudShapes_MakeDisc(middlePixelSize));
        g_images.ringMiddle = JonesHudDpadWidget_AddImage(painter,
            JonesHudShapes_MakeRing(middlePixelSize, normalWidth));
        g_images.ringMiddleHot = JonesHudDpadWidget_AddImage(painter,
            JonesHudShapes_MakeRing(middlePixelSize, lighterWidth));
        g_images.discOuter = JonesHudDpadWidget_AddImage(painter,
            JonesHudShapes_MakeDisc(outerPixelSize));
        g_images.ringOuter = JonesHudDpadWidget_AddImage(painter,
            JonesHudShapes_MakeRing(outerPixelSize, normalWidth));
        g_images.ringOuterHot = JonesHudDpadWidget_AddImage(painter,
            JonesHudShapes_MakeRing(outerPixelSize, lighterWidth));
        g_images.shapeScale = pixelScale;
    }

    bool JonesHudDpadWidget_HasFinishedIconSet(void)
    {
        for ( int inventoryId : kJonesHudDpadIconIds )
        {
            if ( JonesHudIcons_Get(inventoryId) != nullptr )
            {
                return true;
            }
        }
        return false;
    }

    void JonesHudDpadWidget_ForgetIcon(JonesHudDpadWidgetIconCache& cache)
    {
        cache.image = 0;
        cache.inventoryId = 0;
        cache.pixelSize = 0;
        cache.generation = 0;
        cache.bShowName = false;
    }

    void JonesHudDpadWidget_EnsureIcon(babylon::uirender::RenderPainter& painter,
        JonesHudDpadWidgetIconCache& cache, int inventoryId, uint32_t pixelSize,
        uint32_t generation, bool bSetExists)
    {
        if ( inventoryId == 0 )
        {
            JonesHudDpadWidget_ReleaseImage(painter, cache.image);
            JonesHudDpadWidget_ForgetIcon(cache);
            return;
        }

        if ( cache.pixelSize == pixelSize && cache.generation == generation
            && cache.inventoryId == inventoryId )
        {
            return;
        }

        JonesHudDpadWidget_ReleaseImage(painter, cache.image);
        JonesHudDpadWidget_ForgetIcon(cache);
        cache.inventoryId = inventoryId;
        cache.pixelSize = pixelSize;
        cache.generation = generation;

        const JonesHudIconImage* pSource = JonesHudIcons_Get(inventoryId);
        if ( pSource )
        {
            JonesHudIconImage made;
            if ( JonesHudIconImage_Make(pSource, JONESHUDICON_SILHOUETTE, pixelSize, &made) )
            {
                babylon::image::Image image;
                image.width = made.width;
                image.height = made.height;
                const std::size_t numBytes = static_cast<std::size_t>(made.width)
                    * made.height * 4u;
                if ( made.pPixels && numBytes > 0u )
                {
                    image.pixels.assign(made.pPixels, made.pPixels + numBytes);
                    cache.image = JonesHudDpadWidget_AddImage(painter, image);
                }
                JonesHudIconImage_Free(&made);
            }
        }

        if ( cache.image == 0 && bSetExists )
        {
            cache.bShowName = true;
        }
    }

    const JonesHudDpadWidgetIconCache* JonesHudDpadWidget_FindIconCache(int slot)
    {
        if ( slot < 0 || slot >= kJonesHudDpadNumSlots )
        {
            return nullptr;
        }
        return &g_images.icons[slot];
    }
}

bool JonesHudDpadWidget_WantsDraw(void)
{
    const babylon::input::LastDevice device = stdBabylonEvents_InputState().lastDevice();
    const bool bGamepad = device.device == babylon::input::DeviceClass::Gamepad;
    const bool bModern = sithControl_IsModernGamepadStyle();

    if ( JonesHudDpad_GetMode() != JONESHUD_DPADMODE_OFF && bGamepad && bModern )
    {
        JonesHudIcons_Request();
    }

    if ( !bGamepad || !bModern )
    {
        g_prevDpadMask = 0;
        return false;
    }

    const babylon::input::InputState& input = stdBabylonEvents_InputState();
    std::uint8_t downMask = 0;
    for ( babylon::platform::GamepadId gamepad : input.gamepads() )
    {
        if ( input.gamepadButtonDown(gamepad, babylon::platform::GamepadButton::DpadUp) )
        {
            downMask |= 0x01u;
        }
        if ( input.gamepadButtonDown(gamepad, babylon::platform::GamepadButton::DpadRight) )
        {
            downMask |= 0x02u;
        }
        if ( input.gamepadButtonDown(gamepad, babylon::platform::GamepadButton::DpadDown) )
        {
            downMask |= 0x04u;
        }
        if ( input.gamepadButtonDown(gamepad, babylon::platform::GamepadButton::DpadLeft) )
        {
            downMask |= 0x08u;
        }
    }
    if ( (downMask & static_cast<std::uint8_t>(~g_prevDpadMask)) != 0u )
    {
        JonesHudDpad_NotifyPress();
    }
    g_prevDpadMask = downMask;

    if ( JonesHudDpad_GetOpacity() <= 0.0f )
    {
        return false;
    }

    int aDirectionActions[4];
    JonesHudDpadWidget_ResolveActions(aDirectionActions);
    for ( int i = 0; i < 4; ++i )
    {
        if ( aDirectionActions[i] >= 0 )
        {
            return true;
        }
    }
    return false;
}

void JonesHudDpadWidget_Prepare(JonesHudWidgetFrame& frame)
{
    const float pixelScale = JonesHudDpadWidget_NormalizeScale(frame.pixelScale);
    JonesHudDpadWidgetSlotDraw aSlots[kJonesHudDpadNumSlots];
    std::size_t numSlots = 0;
    if ( !JonesHudDpadWidget_BuildSlots(frame.canvasWidth, pixelScale,
            JonesHudDpad_GetState(), aSlots, kJonesHudDpadNumSlots, numSlots) )
    {
        return;
    }

    JonesHudDpadWidget_EnsureShapes(frame.painter, pixelScale);

    bool bUsed[kJonesHudDpadNumSlots] = { false, false, false, false, false };
    const bool bSetExists = JonesHudDpadWidget_HasFinishedIconSet();
    const uint32_t generation = JonesHudIcons_GetGeneration();
    for ( std::size_t i = 0; i < numSlots; ++i )
    {
        const JonesHudDpadWidgetSlotDraw& draw = aSlots[i];
        if ( draw.slot < 0 || draw.slot >= kJonesHudDpadNumSlots )
        {
            continue;
        }
        bUsed[draw.slot] = true;
        JonesHudDpadWidget_EnsureIcon(frame.painter, g_images.icons[draw.slot],
            draw.pSlot ? draw.pSlot->inventoryId : 0, draw.iconPixelSize, generation,
            bSetExists);
    }
    for ( int slot = 0; slot < kJonesHudDpadNumSlots; ++slot )
    {
        if ( !bUsed[slot] )
        {
            JonesHudDpadWidget_ReleaseImage(frame.painter, g_images.icons[slot].image);
            JonesHudDpadWidget_ForgetIcon(g_images.icons[slot]);
        }
    }
}

void JonesHudDpadWidget_Draw(JonesHudWidgetFrame& frame)
{
    const float fade = JonesHudDpad_GetOpacity();
    if ( fade <= 0.0f )
    {
        return;
    }

    const float pixelScale = JonesHudDpadWidget_NormalizeScale(frame.pixelScale);
    JonesHudDpadWidgetSlotDraw aSlots[kJonesHudDpadNumSlots];
    std::size_t numSlots = 0;
    if ( !JonesHudDpadWidget_BuildSlots(frame.canvasWidth, pixelScale,
            JonesHudDpad_GetState(), aSlots, kJonesHudDpadNumSlots, numSlots) )
    {
        return;
    }

    babylon::uirender::RenderPainter& painter = frame.painter;
    for ( std::size_t i = 0; i < numSlots; ++i )
    {
        const JonesHudDpadWidgetSlotDraw& draw = aSlots[i];
        const bool bMiddle = draw.slot == kJonesHudDpadSlotMiddle;
        const bool bLighterInHand = draw.action == kJonesHudDpadActionLighter
            && draw.pSlot && draw.pSlot->bInHand;

        const babylon::ui::ImageId disc = bMiddle ? g_images.discMiddle : g_images.discOuter;
        if ( disc != 0 )
        {
            babylon::ui::Color tint = kJonesHudDpadDiscTint;
            tint.a *= fade;
            painter.drawImage(disc, draw.slotRect, tint);
        }

        babylon::ui::ImageId ring = 0;
        if ( bMiddle )
        {
            ring = bLighterInHand ? g_images.ringMiddleHot : g_images.ringMiddle;
        }
        else
        {
            ring = bLighterInHand ? g_images.ringOuterHot : g_images.ringOuter;
        }
        if ( ring != 0 )
        {
            babylon::ui::Color tint = bLighterInHand
                ? kJonesHudDpadLighterRingTint : kJonesHudDpadRingTint;
            tint.a *= fade;
            painter.drawImage(ring, draw.slotRect, tint);
        }

        if ( draw.pSlot && draw.pSlot->inventoryId != 0 )
        {
            float iconAlpha = (draw.action == kJonesHudDpadActionPrevious
                || draw.action == kJonesHudDpadActionNext) ? 0.8f : 1.0f;
            if ( !draw.pSlot->bAvailable )
            {
                iconAlpha = 0.3f;
            }

            const JonesHudDpadWidgetIconCache* pCache =
                JonesHudDpadWidget_FindIconCache(draw.slot);
            if ( pCache && pCache->image != 0 )
            {
                babylon::ui::Color tint{ 1.0f, 1.0f, 1.0f, iconAlpha * fade };
                painter.drawImage(pCache->image, draw.iconRect, tint);
            }
            else if ( pCache && pCache->bShowName )
            {
                const char* pKey = JonesHudDpadWidget_ItemNameKey(draw.pSlot->inventoryId);
                if ( pKey )
                {
                    const std::string name = JonesUiContext_ResolveString(pKey);
                    if ( !name.empty() )
                    {
                        const babylon::ui::Size textSize =
                            painter.measureText(frame.font, name);
                        const babylon::ui::Rect clipRect = draw.slotRect;
                        const babylon::ui::Rect textRect{
                            draw.centerX - draw.radius,
                            draw.centerY - textSize.height * 0.5f,
                            draw.radius * 2.0f,
                            textSize.height,
                        };
                        babylon::ui::Color textTint = kJonesHudDpadSilhouetteTint;
                        textTint.a = iconAlpha * fade;
                        painter.pushClip(clipRect);
                        painter.drawText(frame.font, name, textRect,
                            babylon::ui::TextAlign::Center, textTint);
                        painter.popClip();
                    }
                }
            }
        }

        if ( draw.action == kJonesHudDpadActionHealth && draw.pSlot
            && draw.pSlot->count >= 2 )
        {
            char aCount[16] = { 0 };
            std::snprintf(aCount, sizeof(aCount), "%d", draw.pSlot->count);
            const babylon::ui::Size textSize = painter.measureText(frame.font, aCount);
            const float centerX = draw.centerX + kJonesHudDpadCountOffset;
            const float centerY = draw.centerY + kJonesHudDpadCountOffset;
            const babylon::ui::Rect textRect{
                centerX - textSize.width * 0.5f,
                centerY - textSize.height * 0.5f,
                textSize.width,
                textSize.height,
            };
            babylon::ui::Color textTint = kJonesHudDpadSilhouetteTint;
            textTint.a = fade;
            painter.drawText(frame.font, aCount, textRect, babylon::ui::TextAlign::Center,
                textTint);
        }
    }
}

void JonesHudDpadWidget_Reset(void)
{
    // The host drops the painter with it, so only forget the ids and cache keys here.
    std::memset(&g_images, 0, sizeof(g_images));
}

#ifdef J3D_TEST
void JonesHudDpadWidget_SetSchemeForTest(const JonesControlsScheme* pScheme)
{
    g_pSchemeForTest = pScheme;
}

std::size_t JonesHudDpadWidget_DescribeForTest(float canvasWidth, float pixelScale,
    JonesHudDpadWidgetSlotForTest* pOut, std::size_t maxSlots)
{
    JonesHudDpadWidgetSlotDraw aSlots[kJonesHudDpadNumSlots];
    std::size_t numSlots = 0;
    if ( !JonesHudDpadWidget_BuildSlots(canvasWidth,
            JonesHudDpadWidget_NormalizeScale(pixelScale), JonesHudDpad_GetState(),
            aSlots, kJonesHudDpadNumSlots, numSlots) )
    {
        return 0u;
    }

    const std::size_t count = std::min(numSlots, maxSlots);
    for ( std::size_t i = 0; i < count; ++i )
    {
        const JonesHudDpadWidgetSlotDraw& draw = aSlots[i];
        const JonesHudDpadWidgetIconCache* pCache =
            JonesHudDpadWidget_FindIconCache(draw.slot);
        pOut[i].slot = draw.slot;
        pOut[i].action = draw.action;
        pOut[i].inventoryId = draw.pSlot ? draw.pSlot->inventoryId : 0;
        pOut[i].bHasIcon = pCache && pCache->image != 0;
        pOut[i].bShowName = pCache && pCache->bShowName;
        pOut[i].slotRect = draw.slotRect;
        pOut[i].iconRect = draw.iconRect;
    }
    return count;
}

std::size_t JonesHudDpadWidget_ImagesMadeForTest(void)
{
    return g_imagesMade;
}

std::size_t JonesHudDpadWidget_ImagesReleasedForTest(void)
{
    return g_imagesReleased;
}

void JonesHudDpadWidget_ResetStatsForTest(void)
{
    g_imagesMade = 0;
    g_imagesReleased = 0;
}
#endif
