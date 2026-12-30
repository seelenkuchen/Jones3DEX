// Added: shared drawing resources of the weapon wheel and the healing page; see
// JonesWeaponWheelCanvas.h.
#include <Jones3D/Platform/Babylon/JonesWeaponWheelCanvas.h>

#include <Jones3D/Platform/Babylon/JonesHudWheelShapes.h>

#include <babylon/image/Image.h>
#include <babylon/ui/Painter.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <cstring>

namespace JonesWeaponWheelCanvas
{
    namespace
    {
        using namespace JonesWeaponWheelLayout;

        constexpr float kDegreesToRadians = 3.14159265358979323846f / 180.0f;
    }

    babylon::ui::ImageId AddShape(babylon::uirender::RenderPainter& painter,
        const babylon::image::Image& image, bool bSegment, ImageStats& stats)
    {
        const std::uint32_t bytes = bSegment
            ? image.width * image.height * 4u : 0u;
        const babylon::ui::ImageId id = painter.addImage(image);
        if ( id != 0 && !image.pixels.empty() )
        {
            ++stats.imagesMade;
            if ( bSegment )
            {
                stats.segmentBytes += bytes;
            }
        }
        return id;
    }

    std::uint32_t ShapeBytes(const babylon::image::Image& image)
    {
        return image.pixels.empty() ? 0u : image.width * image.height * 4u;
    }

    void ReleaseShape(babylon::uirender::RenderPainter& painter, CachedShape& shape,
        ImageStats& stats)
    {
        if ( shape.id != 0 )
        {
            painter.releaseImage(shape.id);
            ++stats.imagesReleased;
            if ( shape.segmentBytes <= stats.segmentBytes )
            {
                stats.segmentBytes -= shape.segmentBytes;
            }
            else
            {
                stats.segmentBytes = 0;
            }
            shape.id = 0;
            shape.segmentBytes = 0;
        }
    }

    babylon::ui::ImageId AddIcon(babylon::uirender::RenderPainter& painter,
        const babylon::image::Image& image, ImageStats& stats)
    {
        const babylon::ui::ImageId id = painter.addImage(image);
        if ( id != 0 && !image.pixels.empty() )
        {
            ++stats.imagesMade;
        }
        return id;
    }

    void ReleaseIcon(babylon::uirender::RenderPainter& painter, IconCache& icon,
        ImageStats& stats)
    {
        if ( icon.id != 0 )
        {
            painter.releaseImage(icon.id);
            ++stats.imagesReleased;
            icon.id = 0;
        }
    }

    babylon::ui::ImageId AddShadedIcon(babylon::uirender::RenderPainter& painter,
        const JonesHudIconImage* pSource, std::uint32_t pixels, ImageStats& stats)
    {
        if ( !pSource )
        {
            return 0;
        }

        JonesHudIconImage made;
        if ( !JonesHudIconImage_Make(pSource, JONESHUDICON_SHADED, pixels, &made) )
        {
            return 0;
        }

        babylon::image::Image image;
        image.width = made.width;
        image.height = made.height;
        const std::size_t numBytes = static_cast<std::size_t>(made.width) * made.height * 4u;
        babylon::ui::ImageId id = 0;
        if ( made.pPixels && numBytes > 0u )
        {
            image.pixels.assign(made.pPixels, made.pPixels + numBytes);
            id = AddIcon(painter, image, stats);
        }
        JonesHudIconImage_Free(&made);
        return id;
    }

    babylon::image::Image MakeSegmentImage(const Geometry& geometry,
        const SegmentGeometry& segment, int place, int placeCount, float stepDegrees,
        int kind)
    {
        const float scaleX = static_cast<float>(segment.imageWidth) / segment.rect.width;
        const float scaleY = static_cast<float>(segment.imageHeight) / segment.rect.height;
        const float imageScale = (scaleX + scaleY) * 0.5f;
        const float centerX = (geometry.centerX - segment.rect.x) * scaleX;
        const float centerY = (geometry.centerY - segment.rect.y) * scaleY;
        const float inner = kInnerRadius * imageScale;
        const float outer = kOuterRadius * imageScale;
        const float angle = PlaceAngleDegrees(place, placeCount, stepDegrees);
        const float halfAngle = HalfAngleDegrees(stepDegrees);
        if ( kind == kSegmentFill )
        {
            return JonesHudWheelShapes_MakeSegmentFill(segment.imageWidth, segment.imageHeight,
                centerX, centerY, inner, outer, angle, halfAngle);
        }
        const float width = kind == kSegmentOutline
            ? kOutlineWidth * imageScale
            : kOutlineHotWidth * imageScale;
        return JonesHudWheelShapes_MakeSegmentOutline(segment.imageWidth, segment.imageHeight,
            centerX, centerY, inner, outer, angle, halfAngle, width);
    }

    void PrepareCentreFonts(JonesHudWidgetFrame& frame, CentreTextCache& cache,
        const char* pName, float maxWidth, float nameSize, float countSize)
    {
        if ( !cache.bFixedFontsTried )
        {
            cache.bFixedFontsTried = true;
            cache.nameFont = frame.LoadFont(static_cast<int>(nameSize));
            cache.countFont = frame.LoadFont(static_cast<int>(countSize));
        }

        cache.shrunkFont = 0;
        cache.shrunkHeight = 0;
        if ( !pName || pName[0] == '\0' )
        {
            return;
        }

        const babylon::ui::FontId baseFont =
            cache.nameFont != 0 ? cache.nameFont : frame.font;
        if ( baseFont == 0 )
        {
            return;
        }

        const NameLayout layout = MakeNameLayoutWidth(frame.painter, baseFont, pName,
            maxWidth, nameSize);
        if ( layout.bShrunk )
        {
            const int height = static_cast<int>(layout.pixelHeight);
            const babylon::ui::FontId shrunk = frame.LoadFont(height);
            if ( shrunk != 0 )
            {
                cache.shrunkFont = shrunk;
                cache.shrunkHeight = height;
            }
        }
    }

    void DrawCentreText(JonesHudWidgetFrame& frame, const Geometry& geometry,
        const CentreTextCache& cache, const char* pName, const std::string& countText,
        float fade)
    {
        if ( !pName || pName[0] == '\0' )
        {
            return;
        }

        babylon::ui::Painter& painter = frame.painter;
        const babylon::ui::FontId baseFont =
            cache.nameFont != 0 ? cache.nameFont : frame.font;
        if ( baseFont == 0 )
        {
            return;
        }

        const NameLayout layout = MakeNameLayout(painter, baseFont, pName);
        if ( layout.numLines <= 0 )
        {
            return;
        }

        babylon::ui::FontId nameFont = baseFont;
        if ( layout.bShrunk && cache.shrunkFont != 0
            && cache.shrunkHeight == static_cast<int>(layout.pixelHeight) )
        {
            nameFont = cache.shrunkFont;
        }
        const float nameHeight = std::max(1.0f, painter.measureText(nameFont,
            layout.aLines[0]).height);

        babylon::ui::FontId countFont = 0;
        float countHeight = 0.0f;
        if ( !countText.empty() )
        {
            countFont = cache.countFont != 0 ? cache.countFont : frame.font;
            if ( countFont != 0 )
            {
                countHeight = std::max(1.0f,
                    painter.measureText(countFont, countText).height);
            }
        }

        const bool bTwoNameLines = layout.numLines == 2;
        const bool bCountLine = countFont != 0 && !countText.empty();
        const float totalHeight = TextBlockHeight(layout.numLines, nameHeight, bCountLine,
            countHeight);
        float y = geometry.centerY - totalHeight * 0.5f;
        babylon::ui::Color nameTint = kNameTint;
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
            babylon::ui::Color countTint = kCountTint;
            countTint.a = fade;
            drawLine(countFont, countText, y, countHeight, countTint);
        }
    }
}
