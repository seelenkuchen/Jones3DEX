// Added: the weapon wheel's HUD widget; see JonesWeaponWheelWidget.h. The game layer keeps the
// per-place snapshot; this file computes the whole-pixel geometry, makes the antialiased segment,
// disc and shaded icon images ahead a few at a time, and draws them on the real-time clock.
#include <Jones3D/Platform/Babylon/JonesWeaponWheelWidget.h>

#include <Jones3D/Display/JonesHudIconImage.h>
#include <Jones3D/Display/JonesHudIcons.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesHudItemNames.h>
#include <Jones3D/Platform/Babylon/JonesHudShapes.h>
#include <Jones3D/Platform/Babylon/JonesHudWheelShapes.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelSlotsHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelWidgetFade.h>
#include <Jones3D/Platform/Babylon/JonesUiContext.h>

#include <sith/types.h>

#include <std/General/stdPlatform.h>

#include <babylon/image/Image.h>
#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

namespace
{
    using namespace JonesWeaponWheelLayout;

    constexpr float kJonesWheelOutlineWidth     = 0.7f;
    constexpr float kJonesWheelOutlineHotWidth  = 1.4f;
    constexpr int   kJonesWheelImagesPerPrepare = 2;

    constexpr int kJonesWheelSegmentFill     = 0;
    constexpr int kJonesWheelSegmentOutline  = 1;
    constexpr int kJonesWheelSegmentHot      = 2;

    constexpr int kJonesWheelIconNormal = 0;
    constexpr int kJonesWheelIconPointed = 1;

    const babylon::ui::Color kJonesWheelBackdropTint{ 0.0f, 0.0f, 0.0f, 0.35f };
    const babylon::ui::Color kJonesWheelDiscTint{ 0.0f, 0.0f, 0.0f, 0.45f };
    const babylon::ui::Color kJonesWheelOutlineTint{ 243.0f / 255.0f, 234.0f / 255.0f,
        214.0f / 255.0f, 1.0f };
    const babylon::ui::Color kJonesWheelPointedFillTint{ 224.0f / 255.0f, 176.0f / 255.0f,
        80.0f / 255.0f, 1.0f };
    const babylon::ui::Color kJonesWheelNameTint{ 242.0f / 255.0f, 234.0f / 255.0f,
        215.0f / 255.0f, 1.0f };
    const babylon::ui::Color kJonesWheelCountTint{ 224.0f / 255.0f, 176.0f / 255.0f,
        80.0f / 255.0f, 1.0f };

    struct CachedShape
    {
        babylon::ui::ImageId id = 0;
        std::uint32_t segmentBytes = 0;
    };

    struct SegmentCache
    {
        CachedShape fill;
        CachedShape outline;
        CachedShape outlineHot;
    };

    struct IconCache
    {
        babylon::ui::ImageId id = 0;
    };

    struct SegmentDescription
    {
        int place = 0;
        int weaponId = 0;
        float centerAngleDegrees = 0.0f;
        babylon::ui::Rect rect;
        int imageWidth = 0;
        int imageHeight = 0;
        bool bPointed = false;
        float fillAlpha = 0.0f;
        float outlineAlpha = 0.0f;
        bool bFound = false;
        bool bUsable = false;
        bool bDisabled = false;
        int count = JONESWEAPONWHEEL_COUNT_NONE;
        bool bDrawIcon = false;
        float iconAlpha = 0.0f;
        babylon::ui::Rect iconRect;
        bool bShowName = false;
        bool bShowCountLine = false;
        bool bUseNoUseText = false;
        bool bHasFillImage = false;
        bool bHasOutlineImage = false;
        bool bHasIconImage = false;
    };

    struct WheelCache
    {
        bool bValidScale = false;
        float pixelScale = 0.0f;
        bool bValidGeneration = false;
        std::uint32_t iconGeneration = 0;
        CachedShape disc;
        SegmentCache segments[JONESWEAPONWHEEL_NUMPLACES];
        IconCache icons[JONESWEAPONWHEEL_NUMPLACES][2];
        int shapeProgress = 0;
        int iconProgress = 0;
        bool bFixedFontsTried = false;
        babylon::ui::FontId nameFont = 0;
        babylon::ui::FontId countFont = 0;
        babylon::ui::FontId shrunkFont = 0;
        int shrunkHeight = 0;
    };

    WheelCache g_cache;

    std::size_t g_imagesMade = 0;
    std::size_t g_imagesReleased = 0;
    std::size_t g_segmentBytes = 0;

    int JonesWeaponWheelWidget_ShapeTaskCount(void)
    {
        return 1 + JONESWEAPONWHEEL_NUMPLACES * 3;
    }

    int JonesWeaponWheelWidget_IconTaskCount(void)
    {
        return JONESWEAPONWHEEL_NUMPLACES * 2;
    }

    babylon::ui::ImageId JonesWeaponWheelWidget_AddShape(babylon::uirender::RenderPainter& painter,
        const babylon::image::Image& image, bool bSegment)
    {
        const std::uint32_t bytes = bSegment
            ? image.width * image.height * 4u : 0u;
        const babylon::ui::ImageId id = painter.addImage(image);
        if ( id != 0 && !image.pixels.empty() )
        {
            ++g_imagesMade;
            if ( bSegment )
            {
                g_segmentBytes += bytes;
            }
        }
        return id;
    }

    std::uint32_t JonesWeaponWheelWidget_ShapeBytes(const babylon::image::Image& image)
    {
        return image.pixels.empty() ? 0u : image.width * image.height * 4u;
    }

    void JonesWeaponWheelWidget_ReleaseShape(babylon::uirender::RenderPainter& painter,
        CachedShape& shape)
    {
        if ( shape.id != 0 )
        {
            painter.releaseImage(shape.id);
            ++g_imagesReleased;
            if ( shape.segmentBytes <= g_segmentBytes )
            {
                g_segmentBytes -= shape.segmentBytes;
            }
            else
            {
                g_segmentBytes = 0;
            }
            shape.id = 0;
            shape.segmentBytes = 0;
        }
    }

    babylon::ui::ImageId JonesWeaponWheelWidget_AddIcon(babylon::uirender::RenderPainter& painter,
        const babylon::image::Image& image)
    {
        const babylon::ui::ImageId id = painter.addImage(image);
        if ( id != 0 && !image.pixels.empty() )
        {
            ++g_imagesMade;
        }
        return id;
    }

    void JonesWeaponWheelWidget_ReleaseIcon(babylon::uirender::RenderPainter& painter,
        IconCache& icon)
    {
        if ( icon.id != 0 )
        {
            painter.releaseImage(icon.id);
            ++g_imagesReleased;
            icon.id = 0;
        }
    }

    void JonesWeaponWheelWidget_ReleaseAll(babylon::uirender::RenderPainter& painter)
    {
        JonesWeaponWheelWidget_ReleaseShape(painter, g_cache.disc);
        for ( int place = 0; place < JONESWEAPONWHEEL_NUMPLACES; ++place )
        {
            JonesWeaponWheelWidget_ReleaseShape(painter, g_cache.segments[place].fill);
            JonesWeaponWheelWidget_ReleaseShape(painter, g_cache.segments[place].outline);
            JonesWeaponWheelWidget_ReleaseShape(painter, g_cache.segments[place].outlineHot);
            for ( int kind = 0; kind < 2; ++kind )
            {
                JonesWeaponWheelWidget_ReleaseIcon(painter, g_cache.icons[place][kind]);
            }
        }
    }

    void JonesWeaponWheelWidget_ReleaseIcons(babylon::uirender::RenderPainter& painter)
    {
        for ( int place = 0; place < JONESWEAPONWHEEL_NUMPLACES; ++place )
        {
            for ( int kind = 0; kind < 2; ++kind )
            {
                JonesWeaponWheelWidget_ReleaseIcon(painter, g_cache.icons[place][kind]);
            }
        }
    }

    void JonesWeaponWheelWidget_EnsureCacheKeys(babylon::uirender::RenderPainter& painter,
        float pixelScale)
    {
        if ( !g_cache.bValidScale || g_cache.pixelScale != pixelScale )
        {
            JonesWeaponWheelWidget_ReleaseAll(painter);
            std::memset(&g_cache, 0, sizeof(g_cache));
            g_cache.bValidScale = true;
            g_cache.pixelScale = pixelScale;
            g_cache.bValidGeneration = true;
            g_cache.iconGeneration = JonesHudIcons_GetGeneration();
            return;
        }

        const std::uint32_t generation = JonesHudIcons_GetGeneration();
        if ( !g_cache.bValidGeneration || g_cache.iconGeneration != generation )
        {
            JonesWeaponWheelWidget_ReleaseIcons(painter);
            std::memset(g_cache.icons, 0, sizeof(g_cache.icons));
            g_cache.iconProgress = 0;
            g_cache.bValidGeneration = true;
            g_cache.iconGeneration = generation;
        }
    }

    babylon::image::Image JonesWeaponWheelWidget_MakeSegmentImage(const Geometry& geometry,
        const SegmentGeometry& segment, int place, int kind)
    {
        const float scaleX = static_cast<float>(segment.imageWidth) / segment.rect.width;
        const float scaleY = static_cast<float>(segment.imageHeight) / segment.rect.height;
        const float imageScale = (scaleX + scaleY) * 0.5f;
        const float centerX = (geometry.centerX - segment.rect.x) * scaleX;
        const float centerY = (geometry.centerY - segment.rect.y) * scaleY;
        const float inner = kInnerRadius * imageScale;
        const float outer = kOuterRadius * imageScale;
        const float angle = static_cast<float>(place) * kPlaceStepDegrees;
        if ( kind == kJonesWheelSegmentFill )
        {
            return JonesHudWheelShapes_MakeSegmentFill(segment.imageWidth, segment.imageHeight,
                centerX, centerY, inner, outer, angle, kHalfAngle);
        }
        const float width = kind == kJonesWheelSegmentOutline
            ? kJonesWheelOutlineWidth * imageScale
            : kJonesWheelOutlineHotWidth * imageScale;
        return JonesHudWheelShapes_MakeSegmentOutline(segment.imageWidth, segment.imageHeight,
            centerX, centerY, inner, outer, angle, kHalfAngle, width);
    }

    void JonesWeaponWheelWidget_MakeShapeTask(babylon::uirender::RenderPainter& painter,
        const Geometry& geometry, int task)
    {
        if ( task == 0 )
        {
            const std::uint32_t pixels = PixelSize(
                kDiscRadius * 2.0f, geometry.pixelScale);
            const babylon::image::Image image = JonesHudShapes_MakeDisc(pixels);
            g_cache.disc.id = JonesWeaponWheelWidget_AddShape(painter, image, false);
            return;
        }

        const int index = task - 1;
        const int place = index / 3;
        const int kind  = index % 3;
        const SegmentGeometry segment =
            MakeSegmentGeometry(geometry, place);
        const babylon::image::Image image =
            JonesWeaponWheelWidget_MakeSegmentImage(geometry, segment, place, kind);
        CachedShape& shape = kind == kJonesWheelSegmentFill
            ? g_cache.segments[place].fill
            : kind == kJonesWheelSegmentOutline
                ? g_cache.segments[place].outline
                : g_cache.segments[place].outlineHot;
        shape.id = JonesWeaponWheelWidget_AddShape(painter, image, true);
        shape.segmentBytes = JonesWeaponWheelWidget_ShapeBytes(image);
        if ( shape.id == 0 )
        {
            shape.segmentBytes = 0;
        }
    }

    bool JonesWeaponWheelWidget_MakeIconTask(babylon::uirender::RenderPainter& painter,
        const Geometry& geometry, int task)
    {
        const int place = task / 2;
        const int kind  = task % 2;
        const float box = kind == kJonesWheelIconPointed
            ? kIconBoxPointed : kIconBox;
        const std::uint32_t pixels =
            PixelSize(box, geometry.pixelScale);
        const SithWeaponId weaponId = JonesWeaponWheelGame_GetPlaceWeapon(place);
        if ( weaponId == SITHWEAPON_NO_WEAPON )
        {
            return false;
        }
        const JonesHudIconImage* pSource = JonesHudIcons_Get(static_cast<int>(weaponId));
        if ( !pSource )
        {
            return false;
        }

        JonesHudIconImage made;
        if ( !JonesHudIconImage_Make(pSource, JONESHUDICON_SHADED, pixels, &made) )
        {
            return false;
        }

        babylon::image::Image image;
        image.width = made.width;
        image.height = made.height;
        const std::size_t numBytes = static_cast<std::size_t>(made.width) * made.height * 4u;
        if ( made.pPixels && numBytes > 0u )
        {
            image.pixels.assign(made.pPixels, made.pPixels + numBytes);
            g_cache.icons[place][kind].id =
                JonesWeaponWheelWidget_AddIcon(painter, image);
        }
        JonesHudIconImage_Free(&made);
        return g_cache.icons[place][kind].id != 0;
    }

    std::size_t JonesWeaponWheelWidget_DescribeSegment(const Geometry& geometry,
        int place, const JonesWeaponWheelState* pState,
        const JonesWeaponWheelSnapshot* pSnapshot, int pointedPlace,
        SegmentDescription& out)
    {
        const SegmentGeometry segment =
            MakeSegmentGeometry(geometry, place);
        out.place = place;
        const SithWeaponId weaponId = JonesWeaponWheelGame_GetPlaceWeapon(place);
        out.weaponId = static_cast<int>(weaponId);
        out.centerAngleDegrees = static_cast<float>(place) * kPlaceStepDegrees;
        out.rect = segment.rect;
        out.imageWidth = static_cast<int>(segment.imageWidth);
        out.imageHeight = static_cast<int>(segment.imageHeight);
        out.bPointed = place == pointedPlace;

        const bool bValid = pSnapshot && pSnapshot->bValid;
        const bool bFound = bValid && pSnapshot->aPlaces[place].bFound;
        out.bFound = bFound;
        out.bUsable = bValid && pSnapshot->aPlaces[place].bUsable;
        out.bDisabled = bValid && pSnapshot->aPlaces[place].bDisabled;
        if ( out.bPointed )
        {
            out.fillAlpha = out.bUsable ? 0.55f : 0.18f;
            out.outlineAlpha = out.bUsable ? 0.9f : 0.45f;
        }
        else
        {
            out.fillAlpha = out.bUsable ? 0.55f : 0.28f;
            out.outlineAlpha = 0.25f;
        }
        out.count = bValid ? pSnapshot->aPlaces[place].count
            : JONESWEAPONWHEEL_COUNT_NONE;
        out.bDrawIcon = bFound;
        out.iconAlpha = !bFound ? 0.0f : (out.bUsable ? 1.0f : 0.35f);
        out.iconRect = IconRect(geometry, place, out.bPointed);

        const bool bPointedFound = out.bPointed && bFound;
        const char* pKey = JonesHudItemNames_GetKey(out.weaponId);
        out.bShowName = bPointedFound && pKey != nullptr;
        out.bUseNoUseText = bPointedFound && out.bDisabled;
        out.bShowCountLine = bPointedFound
            && (out.bDisabled || out.count != JONESWEAPONWHEEL_COUNT_NONE);
        out.bHasFillImage = g_cache.segments[place].fill.id != 0;
        out.bHasOutlineImage = out.bPointed
            ? g_cache.segments[place].outlineHot.id != 0
            : g_cache.segments[place].outline.id != 0;
        out.bHasIconImage = bValid
            && g_cache.icons[place][out.bPointed ? kJonesWheelIconPointed
                : kJonesWheelIconNormal].id != 0;
        (void)pState;
        return 1u;
    }

    void JonesWeaponWheelWidget_PrepareFonts(JonesHudWidgetFrame& frame)
    {
        if ( !g_cache.bFixedFontsTried )
        {
            g_cache.bFixedFontsTried = true;
            g_cache.nameFont = frame.LoadFont(static_cast<int>(kNameSize));
            g_cache.countFont = frame.LoadFont(static_cast<int>(kCountSize));
        }

        g_cache.shrunkFont = 0;
        g_cache.shrunkHeight = 0;
        const JonesWeaponWheelState* pState = JonesWeaponWheelGame_GetState();
        const JonesWeaponWheelSnapshot* pSnapshot = JonesWeaponWheelGame_GetSnapshot();
        const int pointedPlace = PointedPlace(pState, pSnapshot);
        if ( pointedPlace < 0 || pointedPlace >= JONESWEAPONWHEEL_NUMPLACES
            || !pSnapshot || !pSnapshot->bValid
            || !pSnapshot->aPlaces[pointedPlace].bFound )
        {
            return;
        }

        const SithWeaponId weaponId = JonesWeaponWheelGame_GetPlaceWeapon(pointedPlace);
        const char* pKey = JonesHudItemNames_GetKey(static_cast<int>(weaponId));
        const std::string name = pKey ? JonesUiContext_ResolveString(pKey) : std::string();
        const babylon::ui::FontId baseFont =
            g_cache.nameFont != 0 ? g_cache.nameFont : frame.font;
        if ( name.empty() || baseFont == 0 )
        {
            return;
        }

        const NameLayout layout = MakeNameLayout(frame.painter, baseFont, name.c_str());
        if ( layout.bShrunk )
        {
            const int height = static_cast<int>(layout.pixelHeight);
            const babylon::ui::FontId shrunk = frame.LoadFont(height);
            if ( shrunk != 0 )
            {
                g_cache.shrunkFont = shrunk;
                g_cache.shrunkHeight = height;
            }
        }
    }
}

bool JonesWeaponWheelWidget_WantsDraw(void)
{
    JonesWeaponWheelWidgetFade_Update();
    return JonesWeaponWheelWidgetFade_IsShowing()
        && JonesWeaponWheelWidgetFade_GetOpacity() > 0.0f;
}

bool JonesWeaponWheelWidget_WantsPrepare(void)
{
    if ( !JonesWeaponWheelGame_IsActive() )
    {
        return false;
    }
    JonesHudIcons_Request();
    return true;
}

void JonesWeaponWheelWidget_Prepare(JonesHudWidgetFrame& frame)
{
    const float pixelScale = NormalizeScale(frame.pixelScale);
    JonesWeaponWheelWidget_EnsureCacheKeys(frame.painter, pixelScale);
    JonesWeaponWheelWidget_PrepareFonts(frame);
    JonesWeaponWheelSlotsHint_Prepare(frame);
    JonesWeaponWheelHealthHint_Prepare(frame);
    const Geometry geometry =
        MakeGeometry(frame.canvasWidth, pixelScale);

    int added = 0;
    const int shapeTasks = JonesWeaponWheelWidget_ShapeTaskCount();
    const int iconTasks = JonesWeaponWheelWidget_IconTaskCount();
    while ( added < kJonesWheelImagesPerPrepare
        && (g_cache.shapeProgress < shapeTasks || g_cache.iconProgress < iconTasks) )
    {
        if ( g_cache.shapeProgress < shapeTasks )
        {
            const int task = g_cache.shapeProgress++;
            JonesWeaponWheelWidget_MakeShapeTask(frame.painter, geometry, task);
            ++added;
        }
        else
        {
            const int task = g_cache.iconProgress++;
            if ( JonesWeaponWheelWidget_MakeIconTask(frame.painter, geometry, task) )
            {
                ++added;
            }
        }
    }
}

void JonesWeaponWheelWidget_Draw(JonesHudWidgetFrame& frame)
{
    JonesWeaponWheelWidgetFade_Update();
    const float fade = JonesWeaponWheelWidgetFade_GetOpacity();
    if ( !JonesWeaponWheelWidgetFade_IsShowing() || fade <= 0.0f )
    {
        return;
    }

    const float scale = JonesWeaponWheelWidgetFade_GetScale();
    const Geometry geometry =
        MakeGeometry(frame.canvasWidth, frame.pixelScale);
    const JonesWeaponWheelState* pState = JonesWeaponWheelGame_GetState();
    const JonesWeaponWheelSnapshot* pSnapshot = JonesWeaponWheelGame_GetSnapshot();
    const int pointedPlace = PointedPlace(pState, pSnapshot);

    babylon::uirender::RenderPainter& painter = frame.painter;
    babylon::ui::Color backdrop = kJonesWheelBackdropTint;
    backdrop.a *= fade;
    painter.fillRect(babylon::ui::Rect{ 0.0f, 0.0f, geometry.canvasWidth,
        geometry.canvasHeight }, backdrop);

    for ( int place = 0; place < JONESWEAPONWHEEL_NUMPLACES; ++place )
    {
        SegmentDescription segment;
        JonesWeaponWheelWidget_DescribeSegment(geometry, place, pState, pSnapshot, pointedPlace,
            segment);
        const babylon::ui::Rect rect =
            ScaledRect(segment.rect, geometry, scale);
        const SegmentCache& cache = g_cache.segments[place];

        if ( cache.fill.id != 0 )
        {
            babylon::ui::Color tint = segment.bPointed
                ? kJonesWheelPointedFillTint
                : babylon::ui::Color{ 0.0f, 0.0f, 0.0f, 1.0f };
            tint.a = segment.fillAlpha * fade;
            painter.drawImage(cache.fill.id, rect, tint);
        }
        const CachedShape& outline = segment.bPointed ? cache.outlineHot : cache.outline;
        if ( outline.id != 0 )
        {
            babylon::ui::Color tint = kJonesWheelOutlineTint;
            tint.a = segment.outlineAlpha * fade;
            painter.drawImage(outline.id, rect, tint);
        }

        if ( segment.bDrawIcon )
        {
            const IconCache& icon = g_cache.icons[place][segment.bPointed
                ? kJonesWheelIconPointed : kJonesWheelIconNormal];
            if ( icon.id != 0 )
            {
                const babylon::ui::Rect iconRect =
                    ScaledRect(segment.iconRect, geometry, scale);
                babylon::ui::Color tint{ 1.0f, 1.0f, 1.0f, segment.iconAlpha * fade };
                painter.drawImage(icon.id, iconRect, tint);
            }
        }
    }

    JonesWeaponWheelSlotsHint_DrawAssignedIcons(frame, scale, fade);

    const babylon::ui::Rect discRect =
        ScaledRect(DiscRect(geometry), geometry,
            scale);
    if ( g_cache.disc.id != 0 )
    {
        babylon::ui::Color tint = kJonesWheelDiscTint;
        tint.a *= fade;
        painter.drawImage(g_cache.disc.id, discRect, tint);
    }
    JonesWeaponWheelSlotsHint_Draw(frame, fade);
    JonesWeaponWheelHealthHint_Draw(frame, fade);

    if ( pointedPlace < 0 || pointedPlace >= JONESWEAPONWHEEL_NUMPLACES
        || !pSnapshot || !pSnapshot->bValid
        || !pSnapshot->aPlaces[pointedPlace].bFound )
    {
        return;
    }

    const SithWeaponId weaponId = JonesWeaponWheelGame_GetPlaceWeapon(pointedPlace);
    const char* pKey = JonesHudItemNames_GetKey(static_cast<int>(weaponId));
    const std::string name = pKey ? JonesUiContext_ResolveString(pKey) : std::string();
    if ( name.empty() )
    {
        return;
    }

    const babylon::ui::FontId baseFont =
        g_cache.nameFont != 0 ? g_cache.nameFont : frame.font;
    if ( baseFont == 0 )
    {
        return;
    }

    const NameLayout layout = MakeNameLayout(painter, baseFont, name.c_str());
    if ( layout.numLines <= 0 )
    {
        return;
    }

    babylon::ui::FontId nameFont = baseFont;
    if ( layout.bShrunk && g_cache.shrunkFont != 0
        && g_cache.shrunkHeight == static_cast<int>(layout.pixelHeight) )
    {
        nameFont = g_cache.shrunkFont;
    }
    const float nameHeight = std::max(1.0f, painter.measureText(nameFont,
        layout.aLines[0]).height);

    std::string countText;
    if ( pSnapshot->aPlaces[pointedPlace].bDisabled )
    {
        countText = JonesUiContext_ResolveString("JONES_STR_INV_NOUSE");
    }
    else if ( pSnapshot->aPlaces[pointedPlace].count != JONESWEAPONWHEEL_COUNT_NONE )
    {
        char aCount[16] = { 0 };
        std::snprintf(aCount, sizeof(aCount), "%d",
            pSnapshot->aPlaces[pointedPlace].count);
        countText = aCount;
    }

    babylon::ui::FontId countFont = 0;
    float countHeight = 0.0f;
    if ( !countText.empty() )
    {
        countFont = g_cache.countFont != 0 ? g_cache.countFont : frame.font;
        if ( countFont != 0 )
        {
            countHeight = std::max(1.0f, painter.measureText(countFont, countText).height);
        }
        else
        {
            countText.clear();
        }
    }

    const bool bTwoNameLines = layout.numLines == 2;
    const bool bCountLine = !countText.empty();
    const float totalHeight = TextBlockHeight(layout.numLines, nameHeight, bCountLine,
        countHeight);
    float y = geometry.centerY - totalHeight * 0.5f;
    babylon::ui::Color nameTint = kJonesWheelNameTint;
    nameTint.a = fade;
    auto drawLine = [&](babylon::ui::FontId font, const std::string& text, float lineY,
        float lineHeight, const babylon::ui::Color& color)
    {
        painter.drawText(font, text, babylon::ui::Rect{
            geometry.centerX - kNameWidth * 0.5f, lineY, kNameWidth,
            lineHeight }, babylon::ui::TextAlign::Center, color);
    };
    drawLine(nameFont, layout.aLines[0], y, nameHeight, nameTint);
    y += nameHeight;
    if ( bTwoNameLines )
    {
        y += kNameGap;
        drawLine(nameFont, layout.aLines[1], y, nameHeight, nameTint);
        y += nameHeight;
    }
    if ( bCountLine )
    {
        y += kNameGap;
        babylon::ui::Color countTint = kJonesWheelCountTint;
        countTint.a = fade;
        drawLine(countFont, countText, y, countHeight, countTint);
    }
}

void JonesWeaponWheelWidget_Reset(void)
{
    // The host drops the painter with it, so only forget the ids and cache keys here.
    std::memset(&g_cache, 0, sizeof(g_cache));
    g_segmentBytes = 0;
    JonesWeaponWheelSlotsHint_Reset();
    JonesWeaponWheelHealthHint_Reset();
}

#ifdef J3D_TEST
std::size_t JonesWeaponWheelWidget_DescribeForTest(float canvasWidth, float pixelScale,
    JonesWeaponWheelSegmentForTest* pOut, std::size_t maxSegments)
{
    if ( !pOut || maxSegments == 0u )
    {
        return 0u;
    }
    const Geometry geometry =
        MakeGeometry(canvasWidth, pixelScale);
    const JonesWeaponWheelState* pState = JonesWeaponWheelGame_GetState();
    const JonesWeaponWheelSnapshot* pSnapshot = JonesWeaponWheelGame_GetSnapshot();
    const int pointedPlace = PointedPlace(pState, pSnapshot);
    const std::size_t count = std::min<std::size_t>(
        JONESWEAPONWHEEL_NUMPLACES, maxSegments);
    for ( std::size_t i = 0; i < count; ++i )
    {
        SegmentDescription description;
        JonesWeaponWheelWidget_DescribeSegment(geometry, static_cast<int>(i), pState,
            pSnapshot, pointedPlace, description);
        JonesWeaponWheelSegmentForTest& out = pOut[i];
        out.place = description.place;
        out.weaponId = description.weaponId;
        out.centerAngleDegrees = description.centerAngleDegrees;
        out.rect = description.rect;
        out.imageWidth = description.imageWidth;
        out.imageHeight = description.imageHeight;
        out.bPointed = description.bPointed;
        out.fillAlpha = description.fillAlpha;
        out.outlineAlpha = description.outlineAlpha;
        out.bFound = description.bFound;
        out.bUsable = description.bUsable;
        out.bDisabled = description.bDisabled;
        out.count = description.count;
        out.bDrawIcon = description.bDrawIcon;
        out.iconAlpha = description.iconAlpha;
        out.iconRect = description.iconRect;
        out.bShowName = description.bShowName;
        out.bShowCountLine = description.bShowCountLine;
        out.bUseNoUseText = description.bUseNoUseText;
        out.bHasFillImage = description.bHasFillImage;
        out.bHasOutlineImage = description.bHasOutlineImage;
        out.bHasIconImage = description.bHasIconImage;
    }
    return count;
}

babylon::ui::Rect JonesWeaponWheelWidget_DiscRectForTest(float canvasWidth, float pixelScale)
{
    return DiscRect(
        MakeGeometry(canvasWidth, pixelScale));
}

JonesWeaponWheelTextLayoutForTest JonesWeaponWheelWidget_LayoutNameForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId font, const char* pName)
{
    const NameLayout layout = MakeNameLayout(painter, font, pName);
    JonesWeaponWheelTextLayoutForTest out;
    out.numLines = layout.numLines;
    out.bShrunk = layout.bShrunk;
    out.pixelHeight = layout.pixelHeight;
    out.aLines[0] = layout.aLines[0];
    out.aLines[1] = layout.aLines[1];
    return out;
}

float JonesWeaponWheelWidget_TextBlockHeightForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId nameFont, babylon::ui::FontId countFont, const char* pName,
    bool bHasCount)
{
    const NameLayout layout = MakeNameLayout(painter, nameFont, pName);
    if ( layout.numLines <= 0 )
    {
        return 0.0f;
    }
    const float nameHeight = std::max(1.0f,
        painter.measureText(nameFont, layout.aLines[0]).height);
    const float countHeight = bHasCount
        ? std::max(1.0f, painter.measureText(countFont, "0").height) : 0.0f;
    return TextBlockHeight(layout.numLines, nameHeight, bHasCount, countHeight);
}

float JonesWeaponWheelWidget_GetOpacityForTest(void)
{
    JonesWeaponWheelWidgetFade_Update();
    return JonesWeaponWheelWidgetFade_GetOpacity();
}

float JonesWeaponWheelWidget_GetScaleForTest(void)
{
    JonesWeaponWheelWidgetFade_Update();
    return JonesWeaponWheelWidgetFade_GetScale();
}

std::size_t JonesWeaponWheelWidget_ImagesMadeForTest(void)
{
    return g_imagesMade;
}

std::size_t JonesWeaponWheelWidget_ImagesReleasedForTest(void)
{
    return g_imagesReleased;
}

std::size_t JonesWeaponWheelWidget_SegmentImageBytesForTest(void)
{
    return g_segmentBytes;
}

void JonesWeaponWheelWidget_ResetStatsForTest(void)
{
    g_imagesMade = 0;
    g_imagesReleased = 0;
}
#endif
