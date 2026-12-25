// Added: the CPU ring-segment shape images of the weapon wheel: antialiased fill and outline.
#include <doctest.h>

#include <Jones3D/Platform/Babylon/JonesHudWheelShapes.h>

#include <cstddef>
#include <cstdint>

namespace
{
    std::uint8_t AlphaAt(const babylon::image::Image& image, std::uint32_t x, std::uint32_t y)
    {
        return image.pixels[(static_cast<std::size_t>(y) * image.width + x) * 4u + 3u];
    }

    std::size_t CountPartialAlpha(const babylon::image::Image& image)
    {
        std::size_t count = 0;
        for ( std::size_t i = 3u; i < image.pixels.size(); i += 4u )
        {
            if ( image.pixels[i] > 0 && image.pixels[i] < 255 )
            {
                ++count;
            }
        }
        return count;
    }
}

TEST_CASE("the segment fill is solid inside, empty outside and soft at the edges")
{
    const babylon::image::Image fill = JonesHudWheelShapes_MakeSegmentFill(64u, 64u,
        32.0f, 32.0f, 10.0f, 28.0f, 0.0f, 30.0f);
    REQUIRE(fill.width == 64u);
    REQUIRE(fill.height == 64u);
    REQUIRE(fill.pixels.size() == 64u * 64u * 4u);

    // The top wedge: a point midway up at the centre column is inside, the middle and the bottom
    // are outside.
    CHECK(AlphaAt(fill, 32u, 12u) == 255u);
    CHECK(AlphaAt(fill, 32u, 32u) == 0u);
    CHECK(AlphaAt(fill, 32u, 60u) == 0u);
    CHECK(CountPartialAlpha(fill) > 0u);
    CHECK(fill.pixels[0] == 255u);
    CHECK(fill.pixels[1] == 255u);
    CHECK(fill.pixels[2] == 255u);
}

TEST_CASE("the segment outline is a soft band inside the boundary only")
{
    const babylon::image::Image outline = JonesHudWheelShapes_MakeSegmentOutline(64u, 64u,
        32.0f, 32.0f, 10.0f, 28.0f, 0.0f, 30.0f, 3.0f);
    REQUIRE(outline.width == 64u);
    REQUIRE(outline.height == 64u);

    // The outer edge near the top has coverage, while the middle of the wedge is empty.
    CHECK(AlphaAt(outline, 32u, 5u) > 0u);
    CHECK(AlphaAt(outline, 32u, 16u) == 0u);
    CHECK(AlphaAt(outline, 32u, 32u) == 0u);
    CHECK(CountPartialAlpha(outline) > 0u);
}

TEST_CASE("degenerate segment sizes and strokes are empty or transparent")
{
    const babylon::image::Image zero = JonesHudWheelShapes_MakeSegmentFill(0u, 8u,
        0.0f, 0.0f, 10.0f, 20.0f, 0.0f, 30.0f);
    CHECK(zero.width == 0u);
    CHECK(zero.height == 0u);
    CHECK(zero.pixels.empty());

    const babylon::image::Image thin = JonesHudWheelShapes_MakeSegmentOutline(16u, 16u,
        8.0f, 8.0f, 2.0f, 8.0f, 0.0f, 30.0f, 0.0f);
    REQUIRE(thin.width == 16u);
    REQUIRE(thin.height == 16u);
    CHECK(CountPartialAlpha(thin) == 0u);
}
