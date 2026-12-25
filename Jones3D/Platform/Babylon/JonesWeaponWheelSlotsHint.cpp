// Added: the weapon wheel's slot hint and assigned-place button icons; see
// JonesWeaponWheelSlotsHint.h. It reads the active control scheme and last pad type in Prepare,
// loads the two button icons through the host cache, and draws only through the frame painter.
#include <Jones3D/Platform/Babylon/JonesWeaponWheelSlotsHint.h>

#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesHudPadIcons.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>

#include <sith/Gameplay/sithWeaponSlots.h>

#include <std/Babylon/stdBabylonEvents.h>

#include <babylon/input/InputState.h>
#include <babylon/ui/Painter.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
    using namespace JonesWeaponWheelLayout;

    constexpr float kJonesSlotsHintCenterY      = 432.0f;
    constexpr float kJonesSlotsHintLineHeight   = 20.0f;
    constexpr float kJonesSlotsHintIconSize     = 16.0f;
    constexpr float kJonesSlotsHintPadding      = 8.0f;
    constexpr float kJonesSlotsHintGap          = 6.0f;

    constexpr float kJonesSlotsAssignedRadius   = 97.0f;
    constexpr float kJonesSlotsAssignedIconSize = 12.0f;

    const babylon::ui::Color kJonesSlotsHintBackdrop{ 0.0f, 0.0f, 0.0f, 0.45f };
    const babylon::ui::Color kJonesSlotsHintText{ 0.95f, 0.92f, 0.85f, 1.0f };

    struct SlotBinding
    {
        bool bBound = false;
        std::string path;
        babylon::ui::ImageId icon = 0;
    };

    SlotBinding g_leftBinding;
    SlotBinding g_rightBinding;
#ifdef J3D_TEST
    const JonesControlsScheme* g_pSchemeForTest = nullptr;
#endif

    const JonesControlsScheme* JonesWeaponWheelSlotsHint_ActiveScheme(void)
    {
#ifdef J3D_TEST
        if ( g_pSchemeForTest )
        {
            return g_pSchemeForTest;
        }
#endif
        return JonesControlSchemes_GetActiveScheme();
    }

    void JonesWeaponWheelSlotsHint_ResolveBinding(SlotBinding& binding,
        JonesControlActions action, const JonesControlsScheme* pScheme, const char* pSet)
    {
        binding.bBound = false;
        binding.path.clear();

        std::size_t controlId = 0;
        if ( !pScheme
            || !JonesUiButtonLayout_GetDeviceBinding(*pScheme, action,
                JonesUiButtonLayoutDevice::Controller, controlId) )
        {
            return;
        }

        binding.bBound = true;
        binding.path = JonesUiButtonLayout_GetPromptIconPath(controlId,
            JonesUiButtonLayoutDevice::Controller, pSet);
    }

    bool JonesWeaponWheelSlotsHint_ShouldShow(void)
    {
        if ( !JonesWeaponWheelGame_IsPadActive() )
        {
            return false;
        }
        if ( !g_leftBinding.bBound && !g_rightBinding.bBound )
        {
            return false;
        }

        const JonesWeaponWheelState* pState = JonesWeaponWheelGame_GetState();
        const JonesWeaponWheelSnapshot* pSnapshot = JonesWeaponWheelGame_GetSnapshot();
        const int pointedPlace = PointedPlace(pState, pSnapshot);
        if ( pointedPlace < 0 || pointedPlace >= JONESWEAPONWHEEL_NUMPLACES
            || !pSnapshot || !pSnapshot->bValid
            || !pSnapshot->aPlaces[pointedPlace].bFound )
        {
            return false;
        }

        return true;
    }

    babylon::ui::Rect JonesWeaponWheelSlotsHint_AssignedIconRect(const Geometry& geometry,
        int place, float scale)
    {
        constexpr float kDegreesToRadians = 3.14159265358979323846f / 180.0f;
        const float angle = static_cast<float>(place) * kPlaceStepDegrees
            * kDegreesToRadians;
        const float x = geometry.centerX + kJonesSlotsAssignedRadius * std::sin(angle);
        const float y = geometry.centerY - kJonesSlotsAssignedRadius * std::cos(angle);
        const std::uint32_t pixels =
            PixelSize(kJonesSlotsAssignedIconSize, geometry.pixelScale);
        return ScaledRect(PixelRect(x, y, pixels, geometry.pixelScale), geometry, scale);
    }

    struct HintLayout
    {
        bool bShown = false;
        bool bLeftBound = false;
        bool bRightBound = false;
        bool bHasOr = false;
        bool bHasLeftIcon = false;
        bool bHasRightIcon = false;
        std::string prefixText;
        std::string orText;
        std::string leftPath;
        std::string rightPath;
        babylon::ui::Rect backdrop;
        babylon::ui::Rect prefixRect;
        babylon::ui::Rect leftIconRect;
        babylon::ui::Rect orRect;
        babylon::ui::Rect rightIconRect;
        babylon::ui::ImageId leftIcon = 0;
        babylon::ui::ImageId rightIcon = 0;
    };

    void JonesWeaponWheelSlotsHint_BuildLayout(const babylon::ui::Painter& painter,
        babylon::ui::FontId font, float canvasWidth, HintLayout* pOut)
    {
        pOut->bLeftBound = g_leftBinding.bBound;
        pOut->bRightBound = g_rightBinding.bBound;
        pOut->bHasLeftIcon = g_leftBinding.icon != 0;
        pOut->bHasRightIcon = g_rightBinding.icon != 0;
        pOut->leftPath = g_leftBinding.path;
        pOut->rightPath = g_rightBinding.path;
        pOut->leftIcon = g_leftBinding.icon;
        pOut->rightIcon = g_rightBinding.icon;
        pOut->bShown = JonesWeaponWheelSlotsHint_ShouldShow();
        if ( !pOut->bShown )
        {
            return;
        }

        const char* pPrefix = JonesUiText_Get("Assign using");
        const char* pOr     = JonesUiText_Get("or");
        pOut->prefixText = pPrefix ? pPrefix : "";
        pOut->orText = pOr ? pOr : "";
        pOut->bHasOr = pOut->bLeftBound && pOut->bRightBound;

        const float prefixWidth = painter.measureText(font, pOut->prefixText).width;
        const float orWidth = pOut->bHasOr
            ? painter.measureText(font, pOut->orText).width : 0.0f;
        int numItems = 1;
        if ( pOut->bLeftBound )
        {
            ++numItems;
        }
        if ( pOut->bHasOr )
        {
            ++numItems;
        }
        if ( pOut->bRightBound )
        {
            ++numItems;
        }
        const float contentWidth = prefixWidth
            + (pOut->bLeftBound ? kJonesSlotsHintIconSize : 0.0f)
            + (pOut->bHasOr ? orWidth : 0.0f)
            + (pOut->bRightBound ? kJonesSlotsHintIconSize : 0.0f)
            + kJonesSlotsHintGap * static_cast<float>(numItems - 1);
        const float width = contentWidth + kJonesSlotsHintPadding * 2.0f;
        const float left = (canvasWidth - width) * 0.5f;
        const float top = kJonesSlotsHintCenterY - kJonesSlotsHintLineHeight * 0.5f;
        pOut->backdrop = babylon::ui::Rect{ left, top, width, kJonesSlotsHintLineHeight };

        float x = left + kJonesSlotsHintPadding;
        pOut->prefixRect = babylon::ui::Rect{ x, top, prefixWidth,
            kJonesSlotsHintLineHeight };
        x += prefixWidth;
        const float iconY = kJonesSlotsHintCenterY - kJonesSlotsHintIconSize * 0.5f;
        if ( pOut->bLeftBound )
        {
            x += kJonesSlotsHintGap;
            pOut->leftIconRect = babylon::ui::Rect{ x, iconY, kJonesSlotsHintIconSize,
                kJonesSlotsHintIconSize };
            x += kJonesSlotsHintIconSize;
        }
        if ( pOut->bHasOr )
        {
            x += kJonesSlotsHintGap;
            pOut->orRect = babylon::ui::Rect{ x, top, orWidth, kJonesSlotsHintLineHeight };
            x += orWidth;
        }
        if ( pOut->bRightBound )
        {
            x += kJonesSlotsHintGap;
            pOut->rightIconRect = babylon::ui::Rect{ x, iconY, kJonesSlotsHintIconSize,
                kJonesSlotsHintIconSize };
        }
    }

    struct AssignedIcon
    {
        int place = 0;
        SithWeaponSlot slot = SITHWEAPONSLOT_LEFT;
        SithWeaponId weaponId = SITHWEAPON_NO_WEAPON;
        babylon::ui::ImageId icon = 0;
        babylon::ui::Rect rect;
    };

    std::size_t JonesWeaponWheelSlotsHint_BuildAssignedIcons(const Geometry& geometry,
        float scale, AssignedIcon* pOut, std::size_t maxIcons)
    {
        if ( !pOut || maxIcons == 0u || !JonesWeaponWheelGame_IsPadActive() )
        {
            return 0u;
        }

        const JonesWeaponWheelSnapshot* pSnapshot = JonesWeaponWheelGame_GetSnapshot();
        if ( !pSnapshot || !pSnapshot->bValid )
        {
            return 0u;
        }

        const SithWeaponId left  = sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT);
        const SithWeaponId right = sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT);
        std::size_t count = 0u;
        for ( int place = 0; place < JONESWEAPONWHEEL_NUMPLACES && count < maxIcons;
            ++place )
        {
            if ( !pSnapshot->aPlaces[place].bFound )
            {
                continue;
            }

            const SithWeaponId weapon = JonesWeaponWheelGame_GetPlaceWeapon(place);
            SithWeaponSlot slot = SITHWEAPONSLOT_NUM;
            babylon::ui::ImageId icon = 0;
            if ( sithWeaponSlots_IsValidWeapon(left) && weapon == left )
            {
                slot = SITHWEAPONSLOT_LEFT;
                icon = g_leftBinding.icon;
            }
            else if ( sithWeaponSlots_IsValidWeapon(right) && weapon == right )
            {
                slot = SITHWEAPONSLOT_RIGHT;
                icon = g_rightBinding.icon;
            }
            if ( slot == SITHWEAPONSLOT_NUM )
            {
                continue;
            }

            AssignedIcon& out = pOut[count++];
            out.place = place;
            out.slot = slot;
            out.weaponId = weapon;
            out.icon = icon;
            out.rect = JonesWeaponWheelSlotsHint_AssignedIconRect(geometry, place, scale);
        }
        return count;
    }
}

void JonesWeaponWheelSlotsHint_Prepare(JonesHudWidgetFrame& frame)
{
    const JonesControlsScheme* pScheme = JonesWeaponWheelSlotsHint_ActiveScheme();
    const char* pSet = JonesHudPadIcons_GetSet(
        stdBabylonEvents_InputState().lastDevice());

    JonesWeaponWheelSlotsHint_ResolveBinding(g_leftBinding,
        JONESCONTROL_ACTION_PREVWEAPON, pScheme, pSet);
    JonesWeaponWheelSlotsHint_ResolveBinding(g_rightBinding,
        JONESCONTROL_ACTION_NEXTWEAPON, pScheme, pSet);

    g_leftBinding.icon = g_leftBinding.bBound && !g_leftBinding.path.empty()
        ? frame.LoadIcon(g_leftBinding.path.c_str()) : 0;
    g_rightBinding.icon = g_rightBinding.bBound && !g_rightBinding.path.empty()
        ? frame.LoadIcon(g_rightBinding.path.c_str()) : 0;
}

void JonesWeaponWheelSlotsHint_DrawAssignedIcons(JonesHudWidgetFrame& frame, float scale,
    float fade)
{
    const Geometry geometry = MakeGeometry(frame.canvasWidth, frame.pixelScale);
    AssignedIcon aIcons[JONESWEAPONWHEEL_NUMPLACES];
    const std::size_t count = JonesWeaponWheelSlotsHint_BuildAssignedIcons(geometry, scale,
        aIcons, JONESWEAPONWHEEL_NUMPLACES);
    babylon::uirender::RenderPainter& painter = frame.painter;
    for ( std::size_t i = 0; i < count; ++i )
    {
        if ( aIcons[i].icon == 0 )
        {
            continue;
        }

        const babylon::ui::Color tint{ 1.0f, 1.0f, 1.0f, fade };
        painter.drawImage(aIcons[i].icon, aIcons[i].rect, tint);
    }
}

void JonesWeaponWheelSlotsHint_Draw(JonesHudWidgetFrame& frame, float fade)
{
    HintLayout layout;
    JonesWeaponWheelSlotsHint_BuildLayout(frame.painter, frame.font, frame.canvasWidth,
        &layout);
    if ( !layout.bShown )
    {
        return;
    }

    babylon::uirender::RenderPainter& painter = frame.painter;
    babylon::ui::Color backdrop = kJonesSlotsHintBackdrop;
    backdrop.a *= fade;
    painter.fillRect(layout.backdrop, backdrop);

    babylon::ui::Color textTint = kJonesSlotsHintText;
    textTint.a *= fade;
    painter.drawText(frame.font, layout.prefixText, layout.prefixRect,
        babylon::ui::TextAlign::Left, textTint);

    const babylon::ui::Color iconTint{ 1.0f, 1.0f, 1.0f, fade };
    if ( layout.bLeftBound && layout.leftIcon != 0 )
    {
        painter.drawImage(layout.leftIcon, layout.leftIconRect, iconTint);
    }
    if ( layout.bHasOr )
    {
        painter.drawText(frame.font, layout.orText, layout.orRect,
            babylon::ui::TextAlign::Left, textTint);
    }
    if ( layout.bRightBound && layout.rightIcon != 0 )
    {
        painter.drawImage(layout.rightIcon, layout.rightIconRect, iconTint);
    }
}

void JonesWeaponWheelSlotsHint_Reset(void)
{
    g_leftBinding = SlotBinding{};
    g_rightBinding = SlotBinding{};
}

#ifdef J3D_TEST
void JonesWeaponWheelSlotsHint_SetSchemeForTest(const JonesControlsScheme* pScheme)
{
    g_pSchemeForTest = pScheme;
}

JonesWeaponWheelSlotsHintLayoutForTest JonesWeaponWheelSlotsHint_DescribeForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId font, float canvasWidth)
{
    HintLayout layout;
    JonesWeaponWheelSlotsHint_BuildLayout(painter, font, canvasWidth, &layout);

    JonesWeaponWheelSlotsHintLayoutForTest out;
    out.bShown = layout.bShown;
    out.bLeftBound = layout.bLeftBound;
    out.bRightBound = layout.bRightBound;
    out.bHasLeftIcon = layout.bHasLeftIcon;
    out.bHasRightIcon = layout.bHasRightIcon;
    out.bHasOr = layout.bHasOr;
    out.prefixText = layout.prefixText;
    out.orText = layout.orText;
    out.leftPath = layout.leftPath;
    out.rightPath = layout.rightPath;
    out.backdrop = layout.backdrop;
    out.prefixRect = layout.prefixRect;
    out.leftIconRect = layout.leftIconRect;
    out.orRect = layout.orRect;
    out.rightIconRect = layout.rightIconRect;
    return out;
}

std::size_t JonesWeaponWheelSlotsHint_DescribeAssignedForTest(float canvasWidth,
    float pixelScale, float scale, JonesWeaponWheelAssignedIconForTest* pOut,
    std::size_t maxIcons)
{
    if ( !pOut || maxIcons == 0u )
    {
        return 0u;
    }

    const Geometry geometry = MakeGeometry(canvasWidth, pixelScale);
    AssignedIcon aIcons[JONESWEAPONWHEEL_NUMPLACES];
    const std::size_t count = JonesWeaponWheelSlotsHint_BuildAssignedIcons(geometry, scale,
        aIcons, std::min(maxIcons, (std::size_t)JONESWEAPONWHEEL_NUMPLACES));
    for ( std::size_t i = 0; i < count; ++i )
    {
        pOut[i].place = aIcons[i].place;
        pOut[i].slot = (int)aIcons[i].slot;
        pOut[i].weaponId = (int)aIcons[i].weaponId;
        pOut[i].bHasIcon = aIcons[i].icon != 0;
        pOut[i].rect = aIcons[i].rect;
    }
    return count;
}
#endif
