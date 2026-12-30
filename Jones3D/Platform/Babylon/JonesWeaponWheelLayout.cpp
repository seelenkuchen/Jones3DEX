// Added: the weapon wheel's shared geometry, whole-pixel rectangles and centre-text layout; see
// JonesWeaponWheelLayout.h.
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>

#include <babylon/ui/Painter.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace JonesWeaponWheelLayout
{
    static_assert(HalfAngleDegrees(kPlaceStepDegrees) == kHalfAngle,
        "the generic half angle must keep the weapon wheel geometry exact");

    namespace
    {
        constexpr float kDegreesToRadians = 3.14159265358979323846f / 180.0f;
        constexpr float kShapeScaleCap = 3.4f;

        bool AngleInRange(float angle, float center, float half)
        {
            float diff = angle - center;
            while ( diff > 180.0f )
            {
                diff -= 360.0f;
            }
            while ( diff < -180.0f )
            {
                diff += 360.0f;
            }
            return std::fabs(diff) <= half;
        }

        void SegmentRelativeBounds(int place, int placeCount, float stepDegrees,
            float& minX, float& maxX, float& minY, float& maxY)
        {
            const float center = PlaceAngleDegrees(place, placeCount, stepDegrees);
            const float halfAngle = HalfAngleDegrees(stepDegrees);
            const float aAngles[2] = { center - halfAngle, center + halfAngle };
            const float aCardinals[4] = { 0.0f, 90.0f, 180.0f, 270.0f };
            float angles[6];
            int numAngles = 0;
            for ( float angle : aAngles )
            {
                angles[numAngles++] = angle;
            }
            for ( float cardinal : aCardinals )
            {
                if ( AngleInRange(cardinal, center, halfAngle) )
                {
                    angles[numAngles++] = cardinal;
                }
            }

            minX = maxX = minY = maxY = 0.0f;
            bool bFirst = true;
            const float aRadii[2] = { kInnerRadius, kOuterRadius };
            for ( int i = 0; i < numAngles; ++i )
            {
                const float angle = angles[i] * kDegreesToRadians;
                const float sinA  = std::sin(angle);
                const float cosA  = std::cos(angle);
                for ( float radius : aRadii )
                {
                    const float x = radius * sinA;
                    const float y = -radius * cosA;
                    if ( bFirst )
                    {
                        minX = maxX = x;
                        minY = maxY = y;
                        bFirst = false;
                    }
                    else
                    {
                        minX = std::min(minX, x);
                        maxX = std::max(maxX, x);
                        minY = std::min(minY, y);
                        maxY = std::max(maxY, y);
                    }
                }
            }
        }
    }

    float NormalizeScale(float pixelScale)
    {
        if ( pixelScale > 0.0f && std::isfinite(pixelScale) )
        {
            return pixelScale;
        }
        return 1.0f;
    }

    Geometry MakeGeometry(float canvasWidth, float pixelScale)
    {
        Geometry geometry;
        geometry.pixelScale = NormalizeScale(pixelScale);
        geometry.canvasWidth = canvasWidth > 0.0f && std::isfinite(canvasWidth)
            ? canvasWidth : 640.0f;
        geometry.centerX = geometry.canvasWidth * 0.5f;
        return geometry;
    }

    std::uint32_t PixelSize(float canvasSize, float pixelScale)
    {
        const long pixels = std::lround(static_cast<double>(canvasSize) * pixelScale);
        return pixels > 0 ? static_cast<std::uint32_t>(pixels) : 1u;
    }

    babylon::ui::Rect PixelRect(float centerX, float centerY, std::uint32_t pixelSize,
        float pixelScale)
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

    babylon::ui::Rect ScaledRect(const babylon::ui::Rect& rect, const Geometry& geometry,
        float scale)
    {
        if ( scale == 1.0f )
        {
            return rect;
        }
        return babylon::ui::Rect{
            geometry.centerX + (rect.x - geometry.centerX) * scale,
            geometry.centerY + (rect.y - geometry.centerY) * scale,
            rect.width * scale,
            rect.height * scale,
        };
    }

    float PlaceAngleDegrees(int place, int placeCount, float stepDegrees)
    {
        const int wrapped = placeCount > 0 ? (place % placeCount + placeCount) % placeCount
            : place;
        return static_cast<float>(wrapped) * stepDegrees;
    }

    SegmentGeometry MakeSegmentGeometry(const Geometry& geometry, int place)
    {
        return MakeSegmentGeometry(geometry, place, JONESWEAPONWHEEL_NUMPLACES,
            kPlaceStepDegrees);
    }

    SegmentGeometry MakeSegmentGeometry(const Geometry& geometry, int place, int placeCount,
        float stepDegrees)
    {
        SegmentGeometry out;
        float minX = 0.0f;
        float maxX = 0.0f;
        float minY = 0.0f;
        float maxY = 0.0f;
        SegmentRelativeBounds(place, placeCount, stepDegrees, minX, maxX, minY, maxY);

        const long x0 = static_cast<long>(std::floor(
            static_cast<double>(geometry.centerX + minX) * geometry.pixelScale));
        const long x1 = static_cast<long>(std::ceil(
            static_cast<double>(geometry.centerX + maxX) * geometry.pixelScale));
        const long y0 = static_cast<long>(std::floor(
            static_cast<double>(geometry.centerY + minY) * geometry.pixelScale));
        const long y1 = static_cast<long>(std::ceil(
            static_cast<double>(geometry.centerY + maxY) * geometry.pixelScale));
        out.pixelWidth  = static_cast<std::uint32_t>(std::max(1L, x1 - x0));
        out.pixelHeight = static_cast<std::uint32_t>(std::max(1L, y1 - y0));
        out.rect.x      = static_cast<float>(x0) / geometry.pixelScale;
        out.rect.y      = static_cast<float>(y0) / geometry.pixelScale;
        out.rect.width  = static_cast<float>(out.pixelWidth) / geometry.pixelScale;
        out.rect.height = static_cast<float>(out.pixelHeight) / geometry.pixelScale;

        const float imageScale = std::min(geometry.pixelScale, kShapeScaleCap);
        const long ix0 = static_cast<long>(std::floor(
            static_cast<double>(geometry.centerX + minX) * imageScale));
        const long ix1 = static_cast<long>(std::ceil(
            static_cast<double>(geometry.centerX + maxX) * imageScale));
        const long iy0 = static_cast<long>(std::floor(
            static_cast<double>(geometry.centerY + minY) * imageScale));
        const long iy1 = static_cast<long>(std::ceil(
            static_cast<double>(geometry.centerY + maxY) * imageScale));
        out.imageWidth  = static_cast<std::uint32_t>(std::max(1L, ix1 - ix0));
        out.imageHeight = static_cast<std::uint32_t>(std::max(1L, iy1 - iy0));
        return out;
    }

    babylon::ui::Rect DiscRect(const Geometry& geometry)
    {
        const std::uint32_t pixels =
            PixelSize(kDiscRadius * 2.0f, geometry.pixelScale);
        return PixelRect(geometry.centerX, geometry.centerY, pixels, geometry.pixelScale);
    }

    babylon::ui::Rect IconRect(const Geometry& geometry, int place, bool bPointed)
    {
        return IconRect(geometry, place, bPointed, JONESWEAPONWHEEL_NUMPLACES,
            kPlaceStepDegrees);
    }

    babylon::ui::Rect IconRect(const Geometry& geometry, int place, bool bPointed,
        int placeCount, float stepDegrees)
    {
        const float angle = PlaceAngleDegrees(place, placeCount, stepDegrees)
            * kDegreesToRadians;
        const float x = geometry.centerX + kIconRadius * std::sin(angle);
        const float y = geometry.centerY - kIconRadius * std::cos(angle);
        const std::uint32_t pixels =
            PixelSize(bPointed ? kIconBoxPointed : kIconBox, geometry.pixelScale);
        return PixelRect(x, y, pixels, geometry.pixelScale);
    }

    int PointedPlace(const JonesWeaponWheelState* pState,
        const JonesWeaponWheelSnapshot* pSnapshot)
    {
        if ( pState && pState->bOpen )
        {
            return pState->pointedPlace;
        }
        if ( pSnapshot && pSnapshot->bValid )
        {
            return pSnapshot->pointedPlace;
        }
        return -1;
    }

    NameLayout MakeNameLayoutWidth(const babylon::ui::Painter& painter,
        babylon::ui::FontId font, const char* pName, float maxWidth, float baseSize)
    {
        NameLayout layout;
        if ( !pName || pName[0] == '\0' || !(maxWidth > 0.0f) || !(baseSize > 0.0f) )
        {
            return layout;
        }

        const std::string name(pName);
        const float fullWidth = painter.measureText(font, name).width;
        if ( fullWidth <= maxWidth )
        {
            layout.numLines = 1;
            layout.aLines[0] = name;
            layout.pixelHeight = baseSize;
            return layout;
        }

        std::size_t bestPos = std::string::npos;
        float bestWidth = std::numeric_limits<float>::max();
        std::string bestLeft;
        std::string bestRight;
        for ( std::size_t pos = name.find(' '); pos != std::string::npos;
            pos = name.find(' ', pos + 1) )
        {
            if ( pos == 0 || pos + 1 >= name.size() )
            {
                continue;
            }
            std::string left = name.substr(0, pos);
            std::string right = name.substr(pos + 1);
            const float leftWidth = painter.measureText(font, left).width;
            const float rightWidth = painter.measureText(font, right).width;
            const float width = std::max(leftWidth, rightWidth);
            if ( width < bestWidth )
            {
                bestWidth = width;
                bestPos = pos;
                bestLeft = std::move(left);
                bestRight = std::move(right);
            }
        }

        if ( bestPos != std::string::npos )
        {
            layout.numLines = 2;
            layout.aLines[0] = bestLeft;
            layout.aLines[1] = bestRight;
            if ( bestWidth > maxWidth )
            {
                layout.pixelHeight = std::max(1.0f, std::floor(
                    baseSize * maxWidth / bestWidth));
                layout.bShrunk = true;
            }
            return layout;
        }

        layout.numLines = 1;
        layout.aLines[0] = name;
        layout.pixelHeight = std::max(1.0f, std::floor(
            baseSize * maxWidth / fullWidth));
        layout.bShrunk = layout.pixelHeight < baseSize;
        return layout;
    }

    NameLayout MakeNameLayout(const babylon::ui::Painter& painter, babylon::ui::FontId font,
        const char* pName)
    {
        return MakeNameLayoutWidth(painter, font, pName, kNameWidth);
    }

    float TextBlockHeight(int numNameLines, float nameLineHeight, bool bHasCount,
        float countLineHeight)
    {
        float total = nameLineHeight;
        if ( numNameLines > 1 )
        {
            total += kNameGap + nameLineHeight;
        }
        if ( bHasCount )
        {
            total += kNameGap + countLineHeight;
        }
        return total;
    }
}
