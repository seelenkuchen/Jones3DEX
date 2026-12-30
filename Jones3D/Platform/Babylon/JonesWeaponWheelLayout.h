// Added: the weapon wheel's shared geometry, whole-pixel rectangles and centre-text layout.
// The widget computes its draw rectangles and image sizes here; the test surface uses the same
// functions so the checked geometry is exactly what is drawn.
#ifndef JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEEL_LAYOUT_H
#define JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEEL_LAYOUT_H
#ifndef __cplusplus
#error "JonesWeaponWheelLayout.h is C++ only: it names babylon::ui types."
#endif

#include <Jones3D/Display/JonesWeaponWheelGame.h>

#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>

#include <cstdint>
#include <string>

namespace JonesWeaponWheelLayout
{
    inline constexpr float kCenterY          = 233.0f;
    inline constexpr float kInnerRadius      = 83.3f;
    inline constexpr float kOuterRadius      = 173.3f;
    inline constexpr float kPlaceStepDegrees = 30.0f;
    inline constexpr float kHalfAngle        = 14.2f;
    // The angular gap between two neighbouring segments; the five-place healing page uses the
    // same gap with its 72 degree step.
    inline constexpr float kSegmentGapDegrees = 1.6f;
    inline constexpr float kIconRadius       = 130.7f;
    inline constexpr float kIconBox          = 53.3f;
    inline constexpr float kIconBoxPointed   = 63.3f;
    inline constexpr float kDiscRadius       = 77.3f;
    inline constexpr float kNameWidth        = 140.0f;
    inline constexpr float kNameSize         = 28.0f;
    inline constexpr float kCountSize        = 21.0f;
    inline constexpr float kNameGap          = 2.0f;

    struct Geometry
    {
        float canvasWidth = 0.0f;
        float canvasHeight = 480.0f;
        float pixelScale = 1.0f;
        float centerX = 0.0f;
        float centerY = kCenterY;
    };

    struct SegmentGeometry
    {
        babylon::ui::Rect rect;
        std::uint32_t imageWidth = 0;
        std::uint32_t imageHeight = 0;
        std::uint32_t pixelWidth = 0;
        std::uint32_t pixelHeight = 0;
    };

    struct NameLayout
    {
        int numLines = 0;
        bool bShrunk = false;
        float pixelHeight = kNameSize;
        std::string aLines[2];
    };

    float NormalizeScale(float pixelScale);
    Geometry MakeGeometry(float canvasWidth, float pixelScale);
    std::uint32_t PixelSize(float canvasSize, float pixelScale);
    babylon::ui::Rect PixelRect(float centerX, float centerY, std::uint32_t pixelSize,
        float pixelScale);
    babylon::ui::Rect ScaledRect(const babylon::ui::Rect& rect, const Geometry& geometry,
        float scale);
    inline constexpr float HalfAngleDegrees(float stepDegrees)
    {
        return stepDegrees * 0.5f - kSegmentGapDegrees * 0.5f;
    }

    // The centre angle of a place in degrees clockwise from the top.
    float PlaceAngleDegrees(int place, int placeCount, float stepDegrees);

    // The weapon wheel's twelve-place geometry, kept as the convenience overloads.
    SegmentGeometry MakeSegmentGeometry(const Geometry& geometry, int place);
    babylon::ui::Rect IconRect(const Geometry& geometry, int place, bool bPointed);
    // The same geometry for any ring of placeCount equal segments of stepDegrees.
    SegmentGeometry MakeSegmentGeometry(const Geometry& geometry, int place, int placeCount,
        float stepDegrees);
    babylon::ui::Rect DiscRect(const Geometry& geometry);
    babylon::ui::Rect IconRect(const Geometry& geometry, int place, bool bPointed,
        int placeCount, float stepDegrees);
    int PointedPlace(const JonesWeaponWheelState* pState,
        const JonesWeaponWheelSnapshot* pSnapshot);
    NameLayout MakeNameLayout(const babylon::ui::Painter& painter, babylon::ui::FontId font,
        const char* pName);
    // Added: the same one- or two-line layout within another maximum line width and base font
    // size; the new inventory row draws its selected name smaller and wider than the wheel's
    // centre disc.
    NameLayout MakeNameLayoutWidth(const babylon::ui::Painter& painter,
        babylon::ui::FontId font, const char* pName, float maxWidth,
        float baseSize = kNameSize);

    // The vertical block of the centre text for the given line heights, used to centre it in
    // the disc.
    float TextBlockHeight(int numNameLines, float nameLineHeight, bool bHasCount,
        float countLineHeight);
}

#endif // JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEEL_LAYOUT_H
