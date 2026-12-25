// Added: the CPU shape images of the D-pad display: white discs and rings with antialiased edges.
#include <doctest.h>

#include <Jones3D/Platform/Babylon/JonesHudShapes.h>

#include <cstddef>
#include <cstdint>
#include <vector>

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

    std::uint8_t MaxAlpha(const babylon::image::Image& image)
    {
        std::uint8_t maxAlpha = 0;
        for ( std::size_t i = 3u; i < image.pixels.size(); i += 4u )
        {
            if ( image.pixels[i] > maxAlpha )
            {
                maxAlpha = image.pixels[i];
            }
        }
        return maxAlpha;
    }
}

TEST_CASE("the disc shape is opaque at the centre, transparent outside and soft at the edge")
{
    const babylon::image::Image disc = JonesHudShapes_MakeDisc(16u);
    REQUIRE(disc.width == 16u);
    REQUIRE(disc.height == 16u);
    REQUIRE(disc.pixels.size() == 16u * 16u * 4u);

    CHECK(AlphaAt(disc, 8u, 8u) == 255u);
    CHECK(AlphaAt(disc, 0u, 0u) == 0u);
    CHECK(AlphaAt(disc, 15u, 15u) == 0u);
    CHECK(CountPartialAlpha(disc) > 0u);
    CHECK(disc.pixels[0] == 255u);
    CHECK(disc.pixels[1] == 255u);
    CHECK(disc.pixels[2] == 255u);
}

TEST_CASE("the ring shape has a hole, an opaque band and soft edges")
{
    const babylon::image::Image ring = JonesHudShapes_MakeRing(16u, 3.0f);
    REQUIRE(ring.width == 16u);
    REQUIRE(ring.height == 16u);

    CHECK(AlphaAt(ring, 8u, 8u) == 0u);
    CHECK(AlphaAt(ring, 0u, 0u) == 0u);
    CHECK(AlphaAt(ring, 8u, 1u) == 255u);
    CHECK(CountPartialAlpha(ring) > 0u);

    // A width that covers the radius becomes a filled centre.
    const babylon::image::Image filled = JonesHudShapes_MakeRing(16u, 10.0f);
    CHECK(AlphaAt(filled, 8u, 8u) == 255u);

    // A non-positive width is an empty transparent ring.
    const babylon::image::Image empty = JonesHudShapes_MakeRing(8u, 0.0f);
    CHECK(MaxAlpha(empty) == 0u);
}

TEST_CASE("shape sizes one and two are valid small images")
{
    const babylon::image::Image discOne = JonesHudShapes_MakeDisc(1u);
    REQUIRE(discOne.width == 1u);
    REQUIRE(discOne.height == 1u);
    CHECK(AlphaAt(discOne, 0u, 0u) == 255u);

    const babylon::image::Image ringOne = JonesHudShapes_MakeRing(1u, 1.0f);
    REQUIRE(ringOne.width == 1u);
    REQUIRE(ringOne.height == 1u);
    CHECK(AlphaAt(ringOne, 0u, 0u) == 255u);

    const babylon::image::Image discTwo = JonesHudShapes_MakeDisc(2u);
    REQUIRE(discTwo.width == 2u);
    REQUIRE(discTwo.height == 2u);
    CHECK(MaxAlpha(discTwo) > 0u);
    CHECK(MaxAlpha(discTwo) < 255u);
    CHECK(CountPartialAlpha(discTwo) == 4u);

    const babylon::image::Image ringTwo = JonesHudShapes_MakeRing(2u, 0.5f);
    REQUIRE(ringTwo.width == 2u);
    REQUIRE(ringTwo.height == 2u);
    CHECK(MaxAlpha(ringTwo) > 0u);
    CHECK(CountPartialAlpha(ringTwo) == 4u);

    const babylon::image::Image zero = JonesHudShapes_MakeDisc(0u);
    CHECK(zero.width == 0u);
    CHECK(zero.height == 0u);
    CHECK(zero.pixels.empty());
}
