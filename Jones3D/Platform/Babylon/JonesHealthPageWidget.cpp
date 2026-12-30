// Added: the healing page's HUD widget; see JonesHealthPageWidget.h. The game layer's snapshot is
// the only state it reads; the shared canvas helpers make its segment and icon images and draw
// the centre text.
#include <Jones3D/Platform/Babylon/JonesHealthPageWidget.h>

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesHudIcons.h>
#include <Jones3D/Platform/Babylon/JonesHudItemNames.h>
#include <Jones3D/Platform/Babylon/JonesHudShapes.h>
#include <Jones3D/Platform/Babylon/JonesUiContext.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelCanvas.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>

#include <sith/Gameplay/sithHealthChoice.h>

#include <babylon/image/Image.h>
#include <babylon/ui/Painter.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace
{
    using namespace JonesWeaponWheelLayout;
    using namespace JonesWeaponWheelCanvas;

    constexpr float kHealthPageStepDegrees = 360.0f
        / static_cast<float>(JONESHEALTHPAGE_NUMPLACES);
    constexpr float kSetIconSize   = 18.0f;
    constexpr float kSetIconOffset = 24.0f;

    struct HealthPageCache
    {
        bool bValidScale = false;
        float pixelScale = 0.0f;
        bool bValidGeneration = false;
        std::uint32_t iconGeneration = 0;
        CachedShape disc;
        SegmentCache segments[JONESHEALTHPAGE_NUMPLACES];
        IconCache icons[JONESHEALTHPAGE_NUMPLACES][2];
        int shapeProgress = 0;
        int iconProgress = 0;
        CentreTextCache centreText;
    };

    HealthPageCache g_cache;
    ImageStats g_stats;

    int JonesHealthPageWidget_ShapeTaskCount(void)
    {
        return 1 + JONESHEALTHPAGE_NUMPLACES * 3;
    }

    int JonesHealthPageWidget_IconTaskCount(void)
    {
        return JONESHEALTHPAGE_NUMPLACES * 2;
    }

    void JonesHealthPageWidget_ReleaseIcon(babylon::uirender::RenderPainter& painter,
        IconCache& icon)
    {
        ReleaseIcon(painter, icon, g_stats);
    }

    void JonesHealthPageWidget_ReleaseAll(babylon::uirender::RenderPainter& painter)
    {
        ReleaseShape(painter, g_cache.disc, g_stats);
        for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
        {
            ReleaseShape(painter, g_cache.segments[place].fill, g_stats);
            ReleaseShape(painter, g_cache.segments[place].outline, g_stats);
            ReleaseShape(painter, g_cache.segments[place].outlineHot, g_stats);
            for ( int kind = 0; kind < 2; ++kind )
            {
                JonesHealthPageWidget_ReleaseIcon(painter, g_cache.icons[place][kind]);
            }
        }
    }

    void JonesHealthPageWidget_ReleaseIcons(babylon::uirender::RenderPainter& painter)
    {
        for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
        {
            for ( int kind = 0; kind < 2; ++kind )
            {
                JonesHealthPageWidget_ReleaseIcon(painter, g_cache.icons[place][kind]);
            }
        }
    }

    void JonesHealthPageWidget_EnsureCacheKeys(babylon::uirender::RenderPainter& painter,
        float pixelScale)
    {
        if ( !g_cache.bValidScale || g_cache.pixelScale != pixelScale )
        {
            JonesHealthPageWidget_ReleaseAll(painter);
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
            JonesHealthPageWidget_ReleaseIcons(painter);
            std::memset(g_cache.icons, 0, sizeof(g_cache.icons));
            g_cache.iconProgress = 0;
            g_cache.bValidGeneration = true;
            g_cache.iconGeneration = generation;
        }
    }

    const char* JonesHealthPageWidget_FallbackKey(int itemId)
    {
        switch ( itemId )
        {
            case 39: return "Small herbs";
            case 49: return "Small health pack";
            case 38: return "Big herbs";
            case 48: return "Big health pack";
            case 46: return "Poison kit";
            default: return nullptr;
        }
    }

    std::string JonesHealthPageWidget_ResolveName(int itemId)
    {
        const char* pKey = JonesHudItemNames_GetKey(itemId);
        std::string name = pKey ? JonesUiContext_ResolveString(pKey) : std::string();
        if ( pKey && !name.empty() && name != pKey )
        {
            return name;
        }

        const char* pFallbackKey = JonesHealthPageWidget_FallbackKey(itemId);
        const char* pFallback = pFallbackKey ? JonesUiText_Get(pFallbackKey) : nullptr;
        return pFallback ? pFallback : "";
    }

    int JonesHealthPageWidget_MarkedPlace(const JonesHealthChoiceSnapshot* pSnapshot)
    {
        if ( !pSnapshot || !pSnapshot->bValid )
        {
            return -1;
        }
        const int place = pSnapshot->pointedPlace;
        return place >= 0 && place < JONESHEALTHPAGE_NUMPLACES ? place : -1;
    }

    bool JonesHealthPageWidget_IsPlaceDisabled(const JonesHealthChoiceSnapshot* pSnapshot,
        int place)
    {
        if ( !pSnapshot || !pSnapshot->bValid
            || place < 0 || place >= JONESHEALTHPAGE_NUMPLACES )
        {
            return false;
        }
        return pSnapshot->aPlaces[place].bCarried
            && !pSnapshot->aPlaces[place].bUsable;
    }

    std::string JonesHealthPageWidget_CentreCountText(
        const JonesHealthChoiceSnapshot* pSnapshot, int place)
    {
        if ( !pSnapshot || place < 0 || place >= JONESHEALTHPAGE_NUMPLACES )
        {
            return "";
        }

        const int itemId = sithHealthChoice_aItems[place];
        if ( itemId == SITHHEALTHCHOICE_POISONKIT && !pSnapshot->bPoisoned )
        {
            const char* pText = JonesUiText_Get("Not poisoned");
            return pText ? pText : "";
        }
        if ( JonesHealthPageWidget_IsPlaceDisabled(pSnapshot, place) )
        {
            return JonesUiContext_ResolveString("JONES_STR_INV_NOUSE");
        }

        char aCount[16] = { 0 };
        const int count = std::max(0, pSnapshot->aPlaces[place].count);
        std::snprintf(aCount, sizeof(aCount), "%d", count);
        return aCount;
    }

    babylon::ui::Rect JonesHealthPageWidget_CountRect(const babylon::ui::Rect& iconRect)
    {
        return babylon::ui::Rect{
            iconRect.x + iconRect.width * 0.5f - kNameWidth * 0.5f,
            iconRect.y + iconRect.height + kNameGap,
            kNameWidth,
            kCountSize,
        };
    }

    float JonesHealthPageWidget_MeasureCountHeight(const babylon::ui::Painter& painter,
        babylon::ui::FontId countFont, const char* pText)
    {
        return std::max(1.0f, painter.measureText(countFont, pText).height);
    }

    babylon::ui::Rect JonesHealthPageWidget_SetIconRect(const Geometry& geometry,
        const babylon::ui::Rect& countRect, float countHeight, int place, float scale)
    {
        // Toward the vertical middle line: right of the count on the two left places, left of
        // it on the two right places and on the top place.
        const float angle = PlaceAngleDegrees(place, JONESHEALTHPAGE_NUMPLACES,
            kHealthPageStepDegrees);
        const float offset = angle > 180.0f ? kSetIconOffset : -kSetIconOffset;
        const float centerX = countRect.x + countRect.width * 0.5f + offset;
        const float centerY = countRect.y + countHeight * 0.5f;
        const std::uint32_t pixels =
            PixelSize(kSetIconSize, geometry.pixelScale);
        return ScaledRect(PixelRect(centerX, centerY, pixels, geometry.pixelScale),
            geometry, scale);
    }

    int JonesHealthPageWidget_SetPlace(const JonesHealthChoiceSnapshot* pSnapshot)
    {
        if ( !pSnapshot || !pSnapshot->bValid || pSnapshot->setItem == 0 )
        {
            return -1;
        }
        for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
        {
            if ( sithHealthChoice_aItems[place] == pSnapshot->setItem )
            {
                return place;
            }
        }
        return -1;
    }

    struct SegmentDescription
    {
        int place = 0;
        int itemId = 0;
        float centerAngleDegrees = 0.0f;
        babylon::ui::Rect rect;
        int imageWidth = 0;
        int imageHeight = 0;
        bool bPointed = false;
        bool bCarried = false;
        bool bUsable = false;
        float fillAlpha = 0.0f;
        float outlineAlpha = 0.0f;
        int count = 0;
        bool bDrawIcon = false;
        float iconAlpha = 0.0f;
        babylon::ui::Rect iconRect;
        babylon::ui::Rect countRect;
        babylon::ui::Color countColor;
        bool bHasFillImage = false;
        bool bHasOutlineImage = false;
        bool bHasIconImage = false;
    };

    void JonesHealthPageWidget_DescribeSegment(const Geometry& geometry, int place,
        const JonesHealthChoiceSnapshot* pSnapshot, int pointedPlace,
        SegmentDescription& out)
    {
        const SegmentGeometry segment = MakeSegmentGeometry(geometry, place,
            JONESHEALTHPAGE_NUMPLACES, kHealthPageStepDegrees);
        out.place = place;
        out.itemId = sithHealthChoice_aItems[place];
        out.centerAngleDegrees = PlaceAngleDegrees(place, JONESHEALTHPAGE_NUMPLACES,
            kHealthPageStepDegrees);
        out.rect = segment.rect;
        out.imageWidth = static_cast<int>(segment.imageWidth);
        out.imageHeight = static_cast<int>(segment.imageHeight);
        out.bPointed = place == pointedPlace;

        const bool bValid = pSnapshot && pSnapshot->bValid;
        out.bCarried = bValid && pSnapshot->aPlaces[place].bCarried;
        out.bUsable = bValid && pSnapshot->aPlaces[place].bUsable;
        out.count = bValid ? std::max(0, pSnapshot->aPlaces[place].count) : 0;
        SegmentAlphas(out.bPointed, out.bUsable, out.fillAlpha, out.outlineAlpha);
        out.bDrawIcon = true;
        out.iconAlpha = out.bUsable ? kUsableIconAlpha : kUnusableIconAlpha;
        out.iconRect = IconRect(geometry, place, out.bPointed,
            JONESHEALTHPAGE_NUMPLACES, kHealthPageStepDegrees);
        out.countRect = JonesHealthPageWidget_CountRect(out.iconRect);
        out.countColor = out.bPointed && out.bUsable ? kNameTint : kCountTint;
        out.bHasFillImage = g_cache.segments[place].fill.id != 0;
        out.bHasOutlineImage = out.bPointed
            ? g_cache.segments[place].outlineHot.id != 0
            : g_cache.segments[place].outline.id != 0;
        out.bHasIconImage = g_cache.icons[place][out.bPointed
            ? kIconPointed : kIconNormal].id != 0;
    }

    void JonesHealthPageWidget_PrepareFonts(JonesHudWidgetFrame& frame)
    {
        const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
        const int markedPlace = JonesHealthPageWidget_MarkedPlace(pSnapshot);
        std::string name;
        if ( markedPlace >= 0 )
        {
            name = JonesHealthPageWidget_ResolveName(
                sithHealthChoice_aItems[markedPlace]);
        }
        PrepareCentreFonts(frame, g_cache.centreText,
            name.empty() ? nullptr : name.c_str());
    }

    void JonesHealthPageWidget_MakeShapeTask(babylon::uirender::RenderPainter& painter,
        const Geometry& geometry, int task)
    {
        if ( task == 0 )
        {
            const std::uint32_t pixels = PixelSize(kDiscRadius * 2.0f,
                geometry.pixelScale);
            const babylon::image::Image image = JonesHudShapes_MakeDisc(pixels);
            g_cache.disc.id = AddShape(painter, image, false, g_stats);
            return;
        }

        const int index = task - 1;
        const int place = index / 3;
        const int kind  = index % 3;
        const SegmentGeometry segment = MakeSegmentGeometry(geometry, place,
            JONESHEALTHPAGE_NUMPLACES, kHealthPageStepDegrees);
        const babylon::image::Image image = MakeSegmentImage(geometry, segment, place,
            JONESHEALTHPAGE_NUMPLACES, kHealthPageStepDegrees, kind);
        CachedShape& shape = kind == kSegmentFill
            ? g_cache.segments[place].fill
            : kind == kSegmentOutline
                ? g_cache.segments[place].outline
                : g_cache.segments[place].outlineHot;
        shape.id = AddShape(painter, image, true, g_stats);
        shape.segmentBytes = ShapeBytes(image);
        if ( shape.id == 0 )
        {
            shape.segmentBytes = 0;
        }
    }

    bool JonesHealthPageWidget_MakeIconTask(babylon::uirender::RenderPainter& painter,
        const Geometry& geometry, int task)
    {
        const int place = task / 2;
        const int kind  = task % 2;
        const float box = kind == kIconPointed ? kIconBoxPointed : kIconBox;
        const std::uint32_t pixels = PixelSize(box, geometry.pixelScale);
        const int itemId = sithHealthChoice_aItems[place];
        const JonesHudIconImage* pSource = JonesHudIcons_Get(itemId);
        if ( !pSource )
        {
            return false;
        }
        g_cache.icons[place][kind].id = AddShadedIcon(painter, pSource, pixels, g_stats);
        return g_cache.icons[place][kind].id != 0;
    }
}

bool JonesHealthPageWidget_IsShown(void)
{
    const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    return pSnapshot && pSnapshot->bValid && pSnapshot->bPageShown;
}

void JonesHealthPageWidget_Prepare(JonesHudWidgetFrame& frame, int maxImages)
{
    const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    if ( !pSnapshot || !pSnapshot->bValid )
    {
        return;
    }

    const float pixelScale = NormalizeScale(frame.pixelScale);
    JonesHealthPageWidget_EnsureCacheKeys(frame.painter, pixelScale);
    JonesHealthPageWidget_PrepareFonts(frame);
    if ( maxImages <= 0 )
    {
        return;
    }

    const Geometry geometry = MakeGeometry(frame.canvasWidth, pixelScale);
    int added = 0;
    const int shapeTasks = JonesHealthPageWidget_ShapeTaskCount();
    const int iconTasks = JonesHealthPageWidget_IconTaskCount();
    while ( added < maxImages
        && (g_cache.shapeProgress < shapeTasks || g_cache.iconProgress < iconTasks) )
    {
        if ( g_cache.shapeProgress < shapeTasks )
        {
            const int task = g_cache.shapeProgress++;
            JonesHealthPageWidget_MakeShapeTask(frame.painter, geometry, task);
            ++added;
        }
        else
        {
            const int task = g_cache.iconProgress++;
            if ( JonesHealthPageWidget_MakeIconTask(frame.painter, geometry, task) )
            {
                ++added;
            }
        }
    }
}

void JonesHealthPageWidget_Draw(JonesHudWidgetFrame& frame, const Geometry& geometry,
    float scale, float fade)
{
    const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    if ( !pSnapshot || !pSnapshot->bValid )
    {
        return;
    }

    babylon::uirender::RenderPainter& painter = frame.painter;
    const int pointedPlace = JonesHealthPageWidget_MarkedPlace(pSnapshot);
    babylon::ui::Rect aCountRect[JONESHEALTHPAGE_NUMPLACES] = {};
    float aCountHeight[JONESHEALTHPAGE_NUMPLACES] = {};
    const babylon::ui::FontId countFont = g_cache.centreText.countFont != 0
        ? g_cache.centreText.countFont : frame.font;
    for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
    {
        SegmentDescription segment;
        JonesHealthPageWidget_DescribeSegment(geometry, place, pSnapshot, pointedPlace,
            segment);
        const babylon::ui::Rect rect = ScaledRect(segment.rect, geometry, scale);
        const SegmentCache& cache = g_cache.segments[place];
        aCountRect[place] = segment.countRect;

        if ( cache.fill.id != 0 )
        {
            babylon::ui::Color tint = segment.bPointed
                ? kPointedFillTint
                : babylon::ui::Color{ 0.0f, 0.0f, 0.0f, 1.0f };
            tint.a = segment.fillAlpha * fade;
            painter.drawImage(cache.fill.id, rect, tint);
        }
        const CachedShape& outline = segment.bPointed ? cache.outlineHot : cache.outline;
        if ( outline.id != 0 )
        {
            babylon::ui::Color tint = kOutlineTint;
            tint.a = segment.outlineAlpha * fade;
            painter.drawImage(outline.id, rect, tint);
        }

        if ( segment.bDrawIcon )
        {
            const IconCache& icon = g_cache.icons[place][segment.bPointed
                ? kIconPointed : kIconNormal];
            if ( icon.id != 0 )
            {
                const babylon::ui::Rect iconRect =
                    ScaledRect(segment.iconRect, geometry, scale);
                babylon::ui::Color tint{ 1.0f, 1.0f, 1.0f, segment.iconAlpha * fade };
                painter.drawImage(icon.id, iconRect, tint);
            }

            char aCount[16] = { 0 };
            std::snprintf(aCount, sizeof(aCount), "%d", segment.count);
            const float countHeight = countFont != 0
                ? JonesHealthPageWidget_MeasureCountHeight(painter, countFont, aCount)
                : kCountSize;
            aCountHeight[place] = countHeight;
            if ( countFont != 0 )
            {
                const babylon::ui::Rect unscaled{
                    segment.countRect.x, segment.countRect.y,
                    segment.countRect.width, countHeight };
                const babylon::ui::Rect countRect =
                    ScaledRect(unscaled, geometry, scale);
                babylon::ui::Color tint = segment.countColor;
                tint.a = segment.iconAlpha * fade;
                painter.drawText(countFont, aCount, countRect,
                    babylon::ui::TextAlign::Center, tint);
            }
        }
    }

    const int setPlace = JonesHealthPageWidget_SetPlace(pSnapshot);
    if ( setPlace >= 0 )
    {
        const babylon::ui::ImageId healthIcon = JonesWeaponWheelHealthHint_GetHealthIcon();
        if ( healthIcon != 0 )
        {
            const babylon::ui::Rect setRect = JonesHealthPageWidget_SetIconRect(geometry,
                aCountRect[setPlace], aCountHeight[setPlace], setPlace, scale);
            const babylon::ui::Color tint{ 1.0f, 1.0f, 1.0f, fade };
            painter.drawImage(healthIcon, setRect, tint);
        }
    }

    const babylon::ui::Rect discRect =
        ScaledRect(DiscRect(geometry), geometry, scale);
    if ( g_cache.disc.id != 0 )
    {
        babylon::ui::Color tint = kDiscTint;
        tint.a *= fade;
        painter.drawImage(g_cache.disc.id, discRect, tint);
    }
}

void JonesHealthPageWidget_DrawCentre(JonesHudWidgetFrame& frame, const Geometry& geometry,
    float fade)
{
    const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    const int place = JonesHealthPageWidget_MarkedPlace(pSnapshot);
    if ( place < 0 )
    {
        return;
    }

    const std::string name = JonesHealthPageWidget_ResolveName(
        sithHealthChoice_aItems[place]);
    if ( name.empty() )
    {
        return;
    }
    const std::string countText = JonesHealthPageWidget_CentreCountText(pSnapshot, place);
    DrawCentreText(frame, geometry, g_cache.centreText, name.c_str(), countText, fade);
}

void JonesHealthPageWidget_Reset(void)
{
    std::memset(&g_cache, 0, sizeof(g_cache));
}

#ifdef J3D_TEST
std::size_t JonesHealthPageWidget_DescribeForTest(float canvasWidth, float pixelScale,
    JonesHealthPageSegmentForTest* pOut, std::size_t maxSegments)
{
    if ( !pOut || maxSegments == 0u )
    {
        return 0u;
    }

    const Geometry geometry = MakeGeometry(canvasWidth, pixelScale);
    const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    const int pointedPlace = JonesHealthPageWidget_MarkedPlace(pSnapshot);
    const std::size_t count = std::min<std::size_t>(
        JONESHEALTHPAGE_NUMPLACES, maxSegments);
    for ( std::size_t i = 0; i < count; ++i )
    {
        SegmentDescription description;
        JonesHealthPageWidget_DescribeSegment(geometry, static_cast<int>(i), pSnapshot,
            pointedPlace, description);
        JonesHealthPageSegmentForTest& out = pOut[i];
        out.place = description.place;
        out.itemId = description.itemId;
        out.centerAngleDegrees = description.centerAngleDegrees;
        out.rect = description.rect;
        out.imageWidth = description.imageWidth;
        out.imageHeight = description.imageHeight;
        out.bPointed = description.bPointed;
        out.bCarried = description.bCarried;
        out.bUsable = description.bUsable;
        out.fillAlpha = description.fillAlpha;
        out.outlineAlpha = description.outlineAlpha;
        out.count = description.count;
        out.bDrawIcon = description.bDrawIcon;
        out.iconAlpha = description.iconAlpha;
        out.iconRect = description.iconRect;
        out.countRect = description.countRect;
        out.countColor = description.countColor;
        out.bHasFillImage = description.bHasFillImage;
        out.bHasOutlineImage = description.bHasOutlineImage;
        out.bHasIconImage = description.bHasIconImage;
    }
    return count;
}

JonesHealthPageSetIconForTest JonesHealthPageWidget_SetIconForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId countFont,
    float canvasWidth, float pixelScale, float scale)
{
    JonesHealthPageSetIconForTest out;
    const Geometry geometry = MakeGeometry(canvasWidth, pixelScale);
    const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    out.place = JonesHealthPageWidget_SetPlace(pSnapshot);
    if ( out.place < 0 )
    {
        return out;
    }
    out.itemId = sithHealthChoice_aItems[out.place];
    out.icon = JonesWeaponWheelHealthHint_GetHealthIcon();
    out.bHasIcon = out.icon != 0;

    const int pointedPlace = JonesHealthPageWidget_MarkedPlace(pSnapshot);
    SegmentDescription segment;
    JonesHealthPageWidget_DescribeSegment(geometry, out.place, pSnapshot,
        pointedPlace, segment);
    char aCount[16] = { 0 };
    std::snprintf(aCount, sizeof(aCount), "%d", segment.count);
    const float countHeight = countFont != 0
        ? JonesHealthPageWidget_MeasureCountHeight(painter, countFont, aCount)
        : kCountSize;
    out.rect = JonesHealthPageWidget_SetIconRect(geometry, segment.countRect,
        countHeight, out.place, scale);
    return out;
}

JonesHealthPageCentreForTest JonesHealthPageWidget_CentreForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId font, float canvasWidth,
    float pixelScale)
{
    (void)canvasWidth;
    (void)pixelScale;
    JonesHealthPageCentreForTest out;
    const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    const int place = JonesHealthPageWidget_MarkedPlace(pSnapshot);
    if ( place < 0 )
    {
        return out;
    }

    out.bShown = true;
    out.name = JonesHealthPageWidget_ResolveName(sithHealthChoice_aItems[place]);
    out.countText = JonesHealthPageWidget_CentreCountText(pSnapshot, place);
    const NameLayout layout = MakeNameLayout(painter, font, out.name.c_str());
    out.numLines = layout.numLines;
    out.bShrunk = layout.bShrunk;
    out.pixelHeight = layout.pixelHeight;
    out.aLines[0] = layout.aLines[0];
    out.aLines[1] = layout.aLines[1];
    return out;
}

std::size_t JonesHealthPageWidget_ImagesMadeForTest(void)
{
    return g_stats.imagesMade;
}

std::size_t JonesHealthPageWidget_ImagesReleasedForTest(void)
{
    return g_stats.imagesReleased;
}

void JonesHealthPageWidget_ResetStatsForTest(void)
{
    g_stats.imagesMade = 0;
    g_stats.imagesReleased = 0;
}
#endif
