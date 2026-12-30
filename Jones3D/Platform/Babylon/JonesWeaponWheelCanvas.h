// Added: shared drawing resources of the weapon wheel and the healing page. Both pages use the
// same palette, segment-shape and shaded-icon caches, and centre text renderer; each widget owns
// its own cache and statistics and passes them in.
#ifndef JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELCANVAS_H
#define JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELCANVAS_H
#ifndef __cplusplus
#error "JonesWeaponWheelCanvas.h is C++ only: it names babylon::ui and render types."
#endif

#include <Jones3D/Display/JonesHudIconImage.h>
#include <Jones3D/Platform/Babylon/JonesHudWidget.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>

#include <babylon/image/Image.h>
#include <babylon/ui/Types.h>

#include <cstddef>
#include <cstdint>
#include <string>

namespace babylon::uirender
{
    class RenderPainter;
}

namespace JonesWeaponWheelCanvas
{
    inline constexpr float kOutlineWidth         = 0.7f;
    inline constexpr float kOutlineHotWidth      = 1.4f;

    inline constexpr int kSegmentFill     = 0;
    inline constexpr int kSegmentOutline  = 1;
    inline constexpr int kSegmentHot      = 2;
    inline constexpr int kIconNormal      = 0;
    inline constexpr int kIconPointed     = 1;

    inline constexpr float kUsableIconAlpha   = 1.0f;
    inline constexpr float kUnusableIconAlpha = 0.35f;

    // Added: the segment alphas shared by the weapon wheel, the healing page and the inventory
    // row. Pointed segments use the brighter outline; unusable segments dim their fill.
    inline constexpr float kSegmentFillAlphaUsable           = 0.55f;
    inline constexpr float kSegmentFillAlphaUnusable         = 0.28f;
    inline constexpr float kSegmentPointedFillAlphaUsable    = 0.55f;
    inline constexpr float kSegmentPointedFillAlphaUnusable  = 0.18f;
    inline constexpr float kSegmentOutlineAlpha              = 0.25f;
    inline constexpr float kSegmentPointedOutlineAlphaUsable = 0.9f;
    inline constexpr float kSegmentPointedOutlineAlphaUnusable = 0.45f;

    inline constexpr babylon::ui::Color kBackdropTint{
        0.0f, 0.0f, 0.0f, 0.35f };
    inline constexpr babylon::ui::Color kDiscTint{
        0.0f, 0.0f, 0.0f, 0.45f };
    inline constexpr babylon::ui::Color kOutlineTint{
        243.0f / 255.0f, 234.0f / 255.0f, 214.0f / 255.0f, 1.0f };
    inline constexpr babylon::ui::Color kPointedFillTint{
        224.0f / 255.0f, 176.0f / 255.0f, 80.0f / 255.0f, 1.0f };
    inline constexpr babylon::ui::Color kNameTint{
        242.0f / 255.0f, 234.0f / 255.0f, 215.0f / 255.0f, 1.0f };
    inline constexpr babylon::ui::Color kCountTint{
        224.0f / 255.0f, 176.0f / 255.0f, 80.0f / 255.0f, 1.0f };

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

    struct ImageStats
    {
        std::size_t imagesMade = 0;
        std::size_t imagesReleased = 0;
        std::size_t segmentBytes = 0;
    };

    struct CentreTextCache
    {
        bool bFixedFontsTried = false;
        babylon::ui::FontId nameFont = 0;
        babylon::ui::FontId countFont = 0;
        babylon::ui::FontId shrunkFont = 0;
        int shrunkHeight = 0;
    };

    // Added: the fill tint shared by the wheels and the inventory row; the caller sets alpha.
    inline babylon::ui::Color SegmentFillTint(bool bPointed)
    {
        return bPointed ? kPointedFillTint : kDiscTint;
    }

    inline void SegmentAlphas(bool bPointed, bool bUsable, float& fillAlpha,
        float& outlineAlpha)
    {
        if ( bPointed )
        {
            fillAlpha = bUsable ? kSegmentPointedFillAlphaUsable
                : kSegmentPointedFillAlphaUnusable;
            outlineAlpha = bUsable ? kSegmentPointedOutlineAlphaUsable
                : kSegmentPointedOutlineAlphaUnusable;
        }
        else
        {
            fillAlpha = bUsable ? kSegmentFillAlphaUsable
                : kSegmentFillAlphaUnusable;
            outlineAlpha = kSegmentOutlineAlpha;
        }
    }

    babylon::ui::ImageId AddShape(babylon::uirender::RenderPainter& painter,
        const babylon::image::Image& image, bool bSegment, ImageStats& stats);
    std::uint32_t ShapeBytes(const babylon::image::Image& image);
    void ReleaseShape(babylon::uirender::RenderPainter& painter, CachedShape& shape,
        ImageStats& stats);
    babylon::ui::ImageId AddIcon(babylon::uirender::RenderPainter& painter,
        const babylon::image::Image& image, ImageStats& stats);
    void ReleaseIcon(babylon::uirender::RenderPainter& painter, IconCache& icon,
        ImageStats& stats);

    // Added: makes one shaded item icon image at pixels x pixels and adds it to the painter,
    // counting it in stats. Returns 0 when the source or the device cannot make it.
    babylon::ui::ImageId AddShadedIcon(babylon::uirender::RenderPainter& painter,
        const JonesHudIconImage* pSource, std::uint32_t pixels, ImageStats& stats);

    // Added: the antialiased segment fill or outline image for one place of a ring.
    babylon::image::Image MakeSegmentImage(const JonesWeaponWheelLayout::Geometry& geometry,
        const JonesWeaponWheelLayout::SegmentGeometry& segment, int place, int placeCount,
        float stepDegrees, int kind);

    // Added: loads the fixed name and count fonts once and the shrunk name font for pName when
    // the name does not fit in one line. Called from Prepare only. The defaults are the wheel's
    // centre disc width and font sizes; the new inventory row passes its smaller sizes.
    void PrepareCentreFonts(JonesHudWidgetFrame& frame, CentreTextCache& cache,
        const char* pName, float maxWidth = JonesWeaponWheelLayout::kNameWidth,
        float nameSize = JonesWeaponWheelLayout::kNameSize,
        float countSize = JonesWeaponWheelLayout::kCountSize);

    // Added: draws the centred item name (one or two lines, shrunk when needed) with the optional
    // count line below it. Caller resolves the name and builds the count text.
    void DrawCentreText(JonesHudWidgetFrame& frame,
        const JonesWeaponWheelLayout::Geometry& geometry, const CentreTextCache& cache,
        const char* pName, const std::string& countText, float fade);
}

#endif // JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELCANVAS_H
