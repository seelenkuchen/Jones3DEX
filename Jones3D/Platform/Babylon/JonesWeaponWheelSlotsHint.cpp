// Added: the weapon wheel's slot hint and assigned-place button icons; see
// JonesWeaponWheelSlotsHint.h. It reads the active control scheme and last pad type in Prepare,
// loads the two button icons through the host cache, and draws only through the frame painter.
#include <Jones3D/Platform/Babylon/JonesWeaponWheelSlotsHint.h>

#include <Jones3D/Platform/Babylon/JonesHealthPageWidget.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHint.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>

#include <sith/Gameplay/sithWeaponSlots.h>

#include <std/General/stdKeys.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
    using namespace JonesWeaponWheelLayout;

    constexpr float kJonesSlotsAssignedRadius   = 97.0f;
    constexpr float kJonesSlotsAssignedIconSize = 12.0f;

    JonesWeaponWheelHint::Binding g_leftBinding;
    JonesWeaponWheelHint::Binding g_rightBinding;
    JonesWeaponWheelHint::Binding g_qBinding;

    bool JonesWeaponWheelSlotsHint_ShouldShow(void)
    {
        if ( !JonesWeaponWheelHint::OpenedByPad()
            || !JonesWeaponWheelGame_IsPadActive()
            || JonesHealthPageWidget_IsShown() )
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
            + (pOut->bLeftBound ? JonesWeaponWheelHint::kIconSize : 0.0f)
            + (pOut->bHasOr ? orWidth : 0.0f)
            + (pOut->bRightBound ? JonesWeaponWheelHint::kIconSize : 0.0f)
            + JonesWeaponWheelHint::kGap * static_cast<float>(numItems - 1);
        const float width = contentWidth + JonesWeaponWheelHint::kPadding * 2.0f;
        const float left = (canvasWidth - width) * 0.5f;
        const float top = JonesWeaponWheelHint::kCenterY
            - JonesWeaponWheelHint::kLineHeight * 0.5f;
        pOut->backdrop = babylon::ui::Rect{ left, top, width,
            JonesWeaponWheelHint::kLineHeight };

        float x = left + JonesWeaponWheelHint::kPadding;
        pOut->prefixRect = babylon::ui::Rect{ x, top, prefixWidth,
            JonesWeaponWheelHint::kLineHeight };
        x += prefixWidth;
        const float iconY = JonesWeaponWheelHint::kCenterY
            - JonesWeaponWheelHint::kIconSize * 0.5f;
        if ( pOut->bLeftBound )
        {
            x += JonesWeaponWheelHint::kGap;
            pOut->leftIconRect = babylon::ui::Rect{ x, iconY,
                JonesWeaponWheelHint::kIconSize, JonesWeaponWheelHint::kIconSize };
            x += JonesWeaponWheelHint::kIconSize;
        }
        if ( pOut->bHasOr )
        {
            x += JonesWeaponWheelHint::kGap;
            pOut->orRect = babylon::ui::Rect{ x, top, orWidth,
                JonesWeaponWheelHint::kLineHeight };
            x += orWidth;
        }
        if ( pOut->bRightBound )
        {
            x += JonesWeaponWheelHint::kGap;
            pOut->rightIconRect = babylon::ui::Rect{ x, iconY,
                JonesWeaponWheelHint::kIconSize, JonesWeaponWheelHint::kIconSize };
        }
    }

    struct AssignedIcon
    {
        int place = 0;
        SithWeaponSlot slot = SITHWEAPONSLOT_LEFT;
        SithWeaponId weaponId = SITHWEAPON_NO_WEAPON;
        bool bQBadge = false;
        babylon::ui::ImageId icon = 0;
        babylon::ui::Rect rect;
    };

    int JonesWeaponWheelSlotsHint_DrawWeaponPlace(SithWeaponId weapon)
    {
        if ( weapon == SITHWEAPON_NO_WEAPON )
        {
            return -1;
        }
        for ( int place = 0; place < JONESWEAPONWHEEL_NUMPLACES; ++place )
        {
            if ( JonesWeaponWheelGame_GetPlaceWeapon(place) == weapon )
            {
                return place;
            }
        }
        return -1;
    }

    std::size_t JonesWeaponWheelSlotsHint_BuildAssignedIcons(const Geometry& geometry,
        float scale, AssignedIcon* pOut, std::size_t maxIcons)
    {
        if ( !pOut || maxIcons == 0u || JonesHealthPageWidget_IsShown() )
        {
            return 0u;
        }

        const JonesWeaponWheelSnapshot* pSnapshot = JonesWeaponWheelGame_GetSnapshot();
        if ( !pSnapshot || !pSnapshot->bValid )
        {
            return 0u;
        }

        if ( JonesWeaponWheelHint::OpenedByKeyboardKey() )
        {
            if ( !JonesWeaponWheelGame_IsKeyboardActive() )
            {
                return 0u;
            }

            const int place = JonesWeaponWheelSlotsHint_DrawWeaponPlace(pSnapshot->drawWeapon);
            if ( place < 0 || !pSnapshot->aPlaces[place].bFound )
            {
                return 0u;
            }

            AssignedIcon& out = pOut[0];
            out.place = place;
            out.slot = SITHWEAPONSLOT_NUM;
            out.weaponId = pSnapshot->drawWeapon;
            out.bQBadge = true;
            out.icon = g_qBinding.icon;
            out.rect = JonesWeaponWheelSlotsHint_AssignedIconRect(geometry, place, scale);
            return 1u;
        }

        if ( !JonesWeaponWheelHint::OpenedByPad() || !JonesWeaponWheelGame_IsPadActive() )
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
            out.bQBadge = false;
            out.icon = icon;
            out.rect = JonesWeaponWheelSlotsHint_AssignedIconRect(geometry, place, scale);
        }
        return count;
    }
}

void JonesWeaponWheelSlotsHint_Prepare(JonesHudWidgetFrame& frame)
{
    JonesWeaponWheelHint::LatchOpener();
    const JonesControlsScheme* pScheme = JonesWeaponWheelHint::ActiveScheme();
    const char* pSet = JonesWeaponWheelHint::PromptSet();

    if ( JonesWeaponWheelHint::OpenedByKeyboardKey() )
    {
        g_leftBinding = JonesWeaponWheelHint::Binding{};
        g_rightBinding = JonesWeaponWheelHint::Binding{};
        JonesWeaponWheelHint::ResolveControl(g_qBinding, STDKEY_Q,
            JonesUiButtonLayoutDevice::KeyboardMouse, pSet);
        JonesWeaponWheelHint::LoadIcon(frame, g_qBinding);
        return;
    }

    g_qBinding = JonesWeaponWheelHint::Binding{};
    JonesWeaponWheelHint::ResolveBinding(g_leftBinding,
        JONESCONTROL_ACTION_PREVWEAPON, pScheme, JonesUiButtonLayoutDevice::Controller, pSet);
    JonesWeaponWheelHint::ResolveBinding(g_rightBinding,
        JONESCONTROL_ACTION_NEXTWEAPON, pScheme, JonesUiButtonLayoutDevice::Controller, pSet);
    JonesWeaponWheelHint::LoadIcon(frame, g_leftBinding);
    JonesWeaponWheelHint::LoadIcon(frame, g_rightBinding);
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
    JonesWeaponWheelHint::DrawBackdrop(painter, layout.backdrop, fade);
    JonesWeaponWheelHint::DrawText(painter, frame.font, layout.prefixText,
        layout.prefixRect, babylon::ui::TextAlign::Left, JonesWeaponWheelHint::kText, fade);
    if ( layout.bLeftBound )
    {
        JonesWeaponWheelHint::DrawIcon(painter, layout.leftIcon, layout.leftIconRect, fade);
    }
    if ( layout.bHasOr )
    {
        JonesWeaponWheelHint::DrawText(painter, frame.font, layout.orText, layout.orRect,
            babylon::ui::TextAlign::Left, JonesWeaponWheelHint::kText, fade);
    }
    if ( layout.bRightBound )
    {
        JonesWeaponWheelHint::DrawIcon(painter, layout.rightIcon, layout.rightIconRect, fade);
    }
}

void JonesWeaponWheelSlotsHint_Reset(void)
{
    g_leftBinding = JonesWeaponWheelHint::Binding{};
    g_rightBinding = JonesWeaponWheelHint::Binding{};
    g_qBinding = JonesWeaponWheelHint::Binding{};
    JonesWeaponWheelHint::ResetOpener();
}

#ifdef J3D_TEST
void JonesWeaponWheelSlotsHint_SetSchemeForTest(const JonesControlsScheme* pScheme)
{
    JonesWeaponWheelHint::SetSchemeForTest(pScheme);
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
        pOut[i].bQBadge = aIcons[i].bQBadge;
        pOut[i].bHasIcon = aIcons[i].icon != 0;
        pOut[i].rect = aIcons[i].rect;
    }
    return count;
}
#endif
