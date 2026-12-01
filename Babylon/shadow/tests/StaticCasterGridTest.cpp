// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/shadow/StaticCasterGrid.h>

#include <babylon/log/CaptureSink.h>

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <vector>

namespace
{
    using namespace babylon::shadow;

    bool boundsAreZero(const Bounds& bounds)
    {
        for ( int axis = 0; axis < 3; ++axis )
        {
            if ( bounds.min[axis] != 0.0f || bounds.max[axis] != 0.0f )
            {
                return false;
            }
        }
        return true;
    }

    void closestPointOnSegment(const float a[3], const float b[3], const float p[3], float out[3])
    {
        const double ab[3] = {
            static_cast<double>(b[0]) - static_cast<double>(a[0]),
            static_cast<double>(b[1]) - static_cast<double>(a[1]),
            static_cast<double>(b[2]) - static_cast<double>(a[2]),
        };
        const double ap[3] = {
            static_cast<double>(p[0]) - static_cast<double>(a[0]),
            static_cast<double>(p[1]) - static_cast<double>(a[1]),
            static_cast<double>(p[2]) - static_cast<double>(a[2]),
        };
        const double lengthSq = ab[0] * ab[0] + ab[1] * ab[1] + ab[2] * ab[2];
        double t = 0.0;
        if ( lengthSq > 0.0 )
        {
            t = (ap[0] * ab[0] + ap[1] * ab[1] + ap[2] * ab[2]) / lengthSq;
            t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
        }
        for ( int axis = 0; axis < 3; ++axis )
        {
            out[axis] = static_cast<float>(static_cast<double>(a[axis]) + t * ab[axis]);
        }
    }

    // The same region method the grid uses, as the brute-force reference.
    void closestPointOnTriangle(const float a[3], const float b[3], const float c[3],
        const float p[3], float out[3])
    {
        const double ab[3] = {
            static_cast<double>(b[0]) - static_cast<double>(a[0]),
            static_cast<double>(b[1]) - static_cast<double>(a[1]),
            static_cast<double>(b[2]) - static_cast<double>(a[2]),
        };
        const double ac[3] = {
            static_cast<double>(c[0]) - static_cast<double>(a[0]),
            static_cast<double>(c[1]) - static_cast<double>(a[1]),
            static_cast<double>(c[2]) - static_cast<double>(a[2]),
        };
        const double ap[3] = {
            static_cast<double>(p[0]) - static_cast<double>(a[0]),
            static_cast<double>(p[1]) - static_cast<double>(a[1]),
            static_cast<double>(p[2]) - static_cast<double>(a[2]),
        };
        const double d1 = ab[0] * ap[0] + ab[1] * ap[1] + ab[2] * ap[2];
        const double d2 = ac[0] * ap[0] + ac[1] * ap[1] + ac[2] * ap[2];
        if ( d1 <= 0.0 && d2 <= 0.0 )
        {
            out[0] = a[0];
            out[1] = a[1];
            out[2] = a[2];
            return;
        }

        const double bp[3] = {
            static_cast<double>(p[0]) - static_cast<double>(b[0]),
            static_cast<double>(p[1]) - static_cast<double>(b[1]),
            static_cast<double>(p[2]) - static_cast<double>(b[2]),
        };
        const double d3 = ab[0] * bp[0] + ab[1] * bp[1] + ab[2] * bp[2];
        const double d4 = ac[0] * bp[0] + ac[1] * bp[1] + ac[2] * bp[2];
        if ( d3 >= 0.0 && d4 <= d3 )
        {
            out[0] = b[0];
            out[1] = b[1];
            out[2] = b[2];
            return;
        }

        const double vc = d1 * d4 - d3 * d2;
        if ( vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0 && d1 > d3 )
        {
            const double v = d1 / (d1 - d3);
            for ( int axis = 0; axis < 3; ++axis )
            {
                out[axis] = static_cast<float>(static_cast<double>(a[axis]) + v * ab[axis]);
            }
            return;
        }

        const double cp[3] = {
            static_cast<double>(p[0]) - static_cast<double>(c[0]),
            static_cast<double>(p[1]) - static_cast<double>(c[1]),
            static_cast<double>(p[2]) - static_cast<double>(c[2]),
        };
        const double d5 = ab[0] * cp[0] + ab[1] * cp[1] + ab[2] * cp[2];
        const double d6 = ac[0] * cp[0] + ac[1] * cp[1] + ac[2] * cp[2];
        if ( d6 >= 0.0 && d5 <= d6 )
        {
            out[0] = c[0];
            out[1] = c[1];
            out[2] = c[2];
            return;
        }

        const double vb = d5 * d2 - d1 * d6;
        if ( vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0 && d2 > d6 )
        {
            const double w = d2 / (d2 - d6);
            for ( int axis = 0; axis < 3; ++axis )
            {
                out[axis] = static_cast<float>(static_cast<double>(a[axis]) + w * ac[axis]);
            }
            return;
        }

        const double va = d3 * d6 - d5 * d4;
        if ( va <= 0.0 && d4 - d3 >= 0.0 && d5 - d6 >= 0.0
            && (d4 - d3) + (d5 - d6) > 0.0 )
        {
            const double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
            for ( int axis = 0; axis < 3; ++axis )
            {
                out[axis] = static_cast<float>(static_cast<double>(b[axis])
                    + w * (static_cast<double>(c[axis]) - static_cast<double>(b[axis])));
            }
            return;
        }

        const double denom = va + vb + vc;
        if ( denom > 0.0 && std::isfinite(denom) )
        {
            const double v = vb / denom;
            const double w = vc / denom;
            for ( int axis = 0; axis < 3; ++axis )
            {
                out[axis] = static_cast<float>(static_cast<double>(a[axis]) + v * ab[axis]
                    + w * ac[axis]);
            }
            return;
        }

        const float* edgeStarts[3] = { a, b, c };
        const float* edgeEnds[3]   = { b, c, a };
        double bestDistance = std::numeric_limits<double>::infinity();
        for ( int edge = 0; edge < 3; ++edge )
        {
            float candidate[3];
            closestPointOnSegment(edgeStarts[edge], edgeEnds[edge], p, candidate);
            double dx = static_cast<double>(candidate[0]) - static_cast<double>(p[0]);
            double dy = static_cast<double>(candidate[1]) - static_cast<double>(p[1]);
            double dz = static_cast<double>(candidate[2]) - static_cast<double>(p[2]);
            const double distance = dx * dx + dy * dy + dz * dz;
            if ( distance < bestDistance )
            {
                bestDistance = distance;
                out[0] = candidate[0];
                out[1] = candidate[1];
                out[2] = candidate[2];
            }
        }
    }

    std::vector<float> bruteForce(const std::vector<float>& positions, const float center[3],
        float radius)
    {
        std::vector<float> result;
        const double radiusSquared = static_cast<double>(radius) * static_cast<double>(radius);
        for ( std::size_t triangle = 0; triangle < positions.size() / 9; ++triangle )
        {
            const float* vertex = positions.data() + triangle * 9;
            float closest[3] = {}; // GCC cannot prove the helper always writes all three
            closestPointOnTriangle(vertex, vertex + 3, vertex + 6, center, closest);
            const double dx = static_cast<double>(closest[0]) - static_cast<double>(center[0]);
            const double dy = static_cast<double>(closest[1]) - static_cast<double>(center[1]);
            const double dz = static_cast<double>(closest[2]) - static_cast<double>(center[2]);
            if ( dx * dx + dy * dy + dz * dz <= radiusSquared )
            {
                for ( int value = 0; value < 9; ++value )
                {
                    result.push_back(vertex[value]);
                }
            }
        }
        return result;
    }
}

TEST_CASE("An empty StaticCasterGrid has no triangles, zero bounds and answers nothing")
{
    StaticCasterGrid grid;
    const float center[3] = { 0.0f, 0.0f, 0.0f };
    std::vector<float> out = { 1.0f, 2.0f };

    CHECK(grid.query(center, 1.0f, &out) == 0);
    CHECK(out.size() == 2);
    CHECK(grid.numTriangles() == 0);
    CHECK(boundsAreZero(grid.bounds()));
}

TEST_CASE("build rejects malformed sizes and non-finite values and keeps the old grid")
{
    StaticCasterGrid grid;
    const std::vector<float> triangle = {
        -1.0f, 0.0f, -2.0f,
         1.0f, 0.0f, -2.0f,
         1.0f, 3.0f,  2.0f,
    };
    REQUIRE(grid.build(triangle));
    const Bounds originalBounds = grid.bounds();

    const float center[3] = { 0.0f, 0.0f, 0.0f };
    std::vector<float> before;
    CHECK(grid.query(center, 4.0f, &before) == 1);

    babylon::log::CaptureSink sink;
    sink.clear();
    const std::vector<float> notWhole = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f };
    CHECK_FALSE(grid.build(notWhole));
    CHECK(sink.records().size() == 1);
    CHECK(grid.numTriangles() == 1);
    CHECK(grid.bounds().min[0] == originalBounds.min[0]);
    CHECK(grid.bounds().max[1] == originalBounds.max[1]);

    sink.clear();
    std::vector<float> notFinite = triangle;
    notFinite[4] = std::numeric_limits<float>::quiet_NaN();
    CHECK_FALSE(grid.build(notFinite));
    CHECK(sink.records().size() == 1);

    std::vector<float> after;
    CHECK(grid.query(center, 4.0f, &after) == 1);
    CHECK(after == before);
}

TEST_CASE("The grid matches brute force on random triangles and queries")
{
    std::mt19937 random(0x5eed1234u);
    std::uniform_real_distribution<float> base(-5.0f, 5.0f);
    std::uniform_real_distribution<float> offset(-0.2f, 0.2f);
    std::uniform_real_distribution<float> radii(0.05f, 2.0f);

    std::vector<float> positions;
    positions.reserve(2000 * 9);
    for ( int triangle = 0; triangle < 2000; ++triangle )
    {
        const float center[3] = { base(random), base(random), base(random) };
        for ( int corner = 0; corner < 3; ++corner )
        {
            for ( int axis = 0; axis < 3; ++axis )
            {
                positions.push_back(center[axis] + offset(random));
            }
        }
    }

    StaticCasterGrid grid;
    REQUIRE(grid.build(positions));

    for ( int query = 0; query < 200; ++query )
    {
        const float center[3] = { base(random), base(random), base(random) };
        const float radius = radii(random);
        const std::vector<float> expected = bruteForce(positions, center, radius);
        std::vector<float> actual;
        const std::size_t count = grid.query(center, radius, &actual);
        CHECK(count == expected.size() / 9);
        CHECK(actual == expected);
    }
}

TEST_CASE("A triangle spanning many cells is returned once")
{
    std::mt19937 random(0x1234abcdu);
    std::uniform_real_distribution<float> offset(0.0f, 0.05f);

    std::vector<float> positions = {
        -5.0f, -5.0f, -5.0f,
         5.0f, -5.0f, -5.0f,
         0.0f,  5.0f,  5.0f,
    };
    const std::vector<float> huge(positions.begin(), positions.begin() + 9);
    for ( int triangle = 0; triangle < 4000; ++triangle )
    {
        const float center[3] = { 4.9f, 4.9f, 4.9f };
        for ( int corner = 0; corner < 3; ++corner )
        {
            for ( int axis = 0; axis < 3; ++axis )
            {
                positions.push_back(center[axis] + offset(random));
            }
        }
    }

    StaticCasterGrid grid;
    REQUIRE(grid.build(positions));
    CHECK(grid.numTriangles() == 4001);

    const float center[3] = { 0.0f, 0.0f, 0.0f };
    std::vector<float> out;
    const std::size_t count = grid.query(center, 100.0f, &out);
    CHECK(count == 4001);
    CHECK(out.size() == positions.size());

    std::size_t hugeCopies = 0;
    for ( std::size_t triangle = 0; triangle < out.size(); triangle += 9 )
    {
        if ( std::equal(huge.begin(), huge.end(),
            out.begin() + static_cast<std::ptrdiff_t>(triangle)) )
        {
            ++hugeCopies;
        }
    }
    CHECK(hugeCopies == 1);
}

TEST_CASE("A flat StaticCasterGrid builds and queries on one plane")
{
    std::mt19937 random(0x0f1a7u);
    std::uniform_real_distribution<float> base(-5.0f, 5.0f);
    std::uniform_real_distribution<float> offset(-0.2f, 0.2f);
    std::uniform_real_distribution<float> radii(0.1f, 2.0f);

    std::vector<float> positions;
    for ( int triangle = 0; triangle < 100; ++triangle )
    {
        const float center[2] = { base(random), base(random) };
        for ( int corner = 0; corner < 3; ++corner )
        {
            positions.push_back(center[0] + offset(random));
            positions.push_back(center[1] + offset(random));
            positions.push_back(0.0f);
        }
    }

    StaticCasterGrid grid;
    REQUIRE(grid.build(positions));
    CHECK(grid.numTriangles() == 100);
    const Bounds bounds = grid.bounds();
    CHECK(bounds.min[2] == 0.0f);
    CHECK(bounds.max[2] == 0.0f);

    for ( int query = 0; query < 20; ++query )
    {
        const float center[3] = { base(random), base(random), 0.0f };
        const float radius = radii(random);
        const std::vector<float> expected = bruteForce(positions, center, radius);
        std::vector<float> actual;
        const std::size_t count = grid.query(center, radius, &actual);
        CHECK(count == expected.size() / 9);
        CHECK(actual == expected);
    }
}

TEST_CASE("query includes a triangle at exactly the radius and excludes one just beyond it")
{
    const std::vector<float> positions = {
        // At distance exactly 1 from (0, 0, 1).
        -1.0f, -1.0f,  0.0f,
         1.0f, -1.0f,  0.0f,
         0.0f,  1.0f,  0.0f,
        // Just beyond it.
        -1.0f, -1.0f, -0.001f,
         1.0f, -1.0f, -0.001f,
         0.0f,  1.0f, -0.001f,
    };

    StaticCasterGrid grid;
    REQUIRE(grid.build(positions));

    const float center[3] = { 0.0f, 0.0f, 1.0f };
    std::vector<float> out;
    CHECK(grid.query(center, 1.0f, &out) == 1);
    REQUIRE(out.size() == 9);
    for ( int value = 0; value < 9; ++value )
    {
        CHECK(out[static_cast<std::size_t>(value)] == positions[static_cast<std::size_t>(value)]);
    }

    std::vector<float> inside;
    CHECK(grid.query(center, 0.9999f, &inside) == 0);
    CHECK(inside.empty());
}

TEST_CASE("A degenerate collinear triangle is found through its closest edge")
{
    const std::vector<float> triangle = {
        0.0f, 0.0f, 0.0f,
        2.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f,
    };

    StaticCasterGrid grid;
    REQUIRE(grid.build(triangle));

    const float center[3] = { 1.0f, 0.1f, 0.0f };
    std::vector<float> out;
    CHECK(grid.query(center, 0.2f, &out) == 1);
    CHECK(out == triangle);

    std::vector<float> miss;
    CHECK(grid.query(center, 0.05f, &miss) == 0);
    CHECK(miss.empty());
}

TEST_CASE("query appends and keeps the existing contents of pOut")
{
    const std::vector<float> triangle = {
        -1.0f, -1.0f, 0.0f,
         1.0f, -1.0f, 0.0f,
         0.0f,  1.0f, 0.0f,
    };

    StaticCasterGrid grid;
    REQUIRE(grid.build(triangle));

    const float center[3] = { 0.0f, 0.0f, 1.0f };
    const std::vector<float> prefix = { 123.0f, -7.0f, 0.25f };
    std::vector<float> out = prefix;
    CHECK(grid.query(center, 1.0f, &out) == 1);
    REQUIRE(out.size() == prefix.size() + triangle.size());
    CHECK(std::equal(prefix.begin(), prefix.end(), out.begin()));
    CHECK(std::equal(triangle.begin(), triangle.end(),
        out.begin() + static_cast<std::ptrdiff_t>(prefix.size())));
}
