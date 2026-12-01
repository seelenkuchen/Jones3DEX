// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/shadow/StaticCasterGrid.h>

#include <babylon/log/Log.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace babylon::shadow
{
namespace
{

    constexpr std::uint64_t kMaxCells = 1u << 20;

    bool finitePosition(const float* p)
    {
        return std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]);
    }
    // The cell a coordinate falls in, clamped so the far face stays in the last cell.
    std::uint32_t cellIndex(float value, float origin, double cellSize, std::uint32_t dim)
    {
        if ( dim <= 1 )
        {
            return 0;
        }
        const double scaled = (static_cast<double>(value) - static_cast<double>(origin)) / cellSize;
        if ( !(scaled > 0.0) )
        {
            return 0;
        }
        const double max = static_cast<double>(dim - 1);
        return static_cast<std::uint32_t>(std::min(std::floor(scaled), max));
    }
    // The number of cells that cover extent on one axis.
    std::uint32_t cellCount(double extent, double cellSize)
    {
        if ( !(extent > 0.0) )
        {
            return 1;
        }
        const double count = std::ceil(extent / cellSize);
        if ( !(count >= 1.0) )
        {
            return 1;
        }
        const double max = static_cast<double>(std::numeric_limits<std::uint32_t>::max());
        return static_cast<std::uint32_t>(std::min(count, max));
    }
    double dot3(const double a[3], const double b[3])
    {
        return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    }
    void copyPoint(const float from[3], float to[3])
    {
        to[0] = from[0];
        to[1] = from[1];
        to[2] = from[2];
    }
    void lerpPoint(const float a[3], const float b[3], double t, float out[3])
    {
        for ( int axis = 0; axis < 3; ++axis )
        {
            out[axis] = static_cast<float>(static_cast<double>(a[axis])
                + t * (static_cast<double>(b[axis]) - static_cast<double>(a[axis])));
        }
    }
    // The point of segment ab closest to p; a zero-length edge returns a.
    void closestPointOnSegment(const float a[3], const float b[3], const float p[3], float out[3])
    {
        double ab[3], ap[3];
        for ( int axis = 0; axis < 3; ++axis )
        {
            ab[axis] = static_cast<double>(b[axis]) - static_cast<double>(a[axis]);
            ap[axis] = static_cast<double>(p[axis]) - static_cast<double>(a[axis]);
        }
        const double lengthSq = dot3(ab, ab);
        const double t = lengthSq > 0.0 ? std::clamp(dot3(ap, ab) / lengthSq, 0.0, 1.0) : 0.0;
        lerpPoint(a, b, t, out);
    }

    // The point of triangle abc closest to p, by Ericson's Voronoi-region
    // method ("Real-Time Collision Detection"). A degenerate triangle falls
    // back to its closest edge.
    void closestPointOnTriangle(const float a[3], const float b[3], const float c[3],
        const float p[3], float out[3])
    {
        double ab[3], ac[3], ap[3], bp[3], cp[3];
        for ( int axis = 0; axis < 3; ++axis )
        {
            ab[axis] = static_cast<double>(b[axis]) - static_cast<double>(a[axis]);
            ac[axis] = static_cast<double>(c[axis]) - static_cast<double>(a[axis]);
            ap[axis] = static_cast<double>(p[axis]) - static_cast<double>(a[axis]);
            bp[axis] = static_cast<double>(p[axis]) - static_cast<double>(b[axis]);
            cp[axis] = static_cast<double>(p[axis]) - static_cast<double>(c[axis]);
        }
        const double d1 = dot3(ab, ap), d2 = dot3(ac, ap);
        const double d3 = dot3(ab, bp), d4 = dot3(ac, bp);
        const double d5 = dot3(ab, cp), d6 = dot3(ac, cp);
        if ( d1 <= 0.0 && d2 <= 0.0 )
        {
            copyPoint(a, out);
            return;
        }
        if ( d3 >= 0.0 && d4 <= d3 )
        {
            copyPoint(b, out);
            return;
        }
        const double vc = d1 * d4 - d3 * d2;
        if ( vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0 && d1 > d3 )
        {
            lerpPoint(a, b, d1 / (d1 - d3), out);
            return;
        }
        if ( d6 >= 0.0 && d5 <= d6 )
        {
            copyPoint(c, out);
            return;
        }
        const double vb = d5 * d2 - d1 * d6;
        if ( vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0 && d2 > d6 )
        {
            lerpPoint(a, c, d2 / (d2 - d6), out);
            return;
        }
        const double va = d3 * d6 - d5 * d4;
        const double bc = (d4 - d3) + (d5 - d6);
        if ( va <= 0.0 && d4 - d3 >= 0.0 && d5 - d6 >= 0.0 && bc > 0.0 )
        {
            lerpPoint(b, c, (d4 - d3) / bc, out);
            return;
        }
        const double denom = va + vb + vc;
        if ( denom > 0.0 && std::isfinite(denom) )
        {
            const double v = vb / denom, w = vc / denom;
            for ( int axis = 0; axis < 3; ++axis )
            {
                out[axis] = static_cast<float>(static_cast<double>(a[axis]) + v * ab[axis]
                    + w * ac[axis]);
            }
            return;
        }
        // Degenerate triangle: use the closest of its three edges.
        const float* starts[3] = { a, b, c }, *ends[3] = { b, c, a };
        double bestDistance = std::numeric_limits<double>::infinity();
        for ( int edge = 0; edge < 3; ++edge )
        {
            float candidate[3];
            closestPointOnSegment(starts[edge], ends[edge], p, candidate);
            const double dx = static_cast<double>(candidate[0]) - static_cast<double>(p[0]);
            const double dy = static_cast<double>(candidate[1]) - static_cast<double>(p[1]);
            const double dz = static_cast<double>(candidate[2]) - static_cast<double>(p[2]);
            const double distance = dx * dx + dy * dy + dz * dz;
            if ( distance < bestDistance )
            {
                bestDistance = distance;
                copyPoint(candidate, out);
            }
        }
    }
    // The cell range a triangle's axis-aligned box overlaps.
    void triangleCellRange(const float* vertex, const float origin[3], double cellSize,
        const std::uint32_t dims[3], std::uint32_t lo[3], std::uint32_t hi[3])
    {
        float triangleMin[3] = { vertex[0], vertex[1], vertex[2] };
        float triangleMax[3] = { vertex[0], vertex[1], vertex[2] };
        for ( int corner = 1; corner < 3; ++corner )
        {
            for ( int axis = 0; axis < 3; ++axis )
            {
                const float value = vertex[corner * 3 + axis];
                triangleMin[axis] = value < triangleMin[axis] ? value : triangleMin[axis];
                triangleMax[axis] = value > triangleMax[axis] ? value : triangleMax[axis];
            }
        }
        for ( int axis = 0; axis < 3; ++axis )
        {
            lo[axis] = cellIndex(triangleMin[axis], origin[axis], cellSize, dims[axis]);
            hi[axis] = cellIndex(triangleMax[axis], origin[axis], cellSize, dims[axis]);
        }
    }
    template <class Function>
    void forEachCell(const std::uint32_t lo[3], const std::uint32_t hi[3],
        const std::uint32_t dims[3], Function function)
    {
        for ( std::uint32_t z = lo[2]; z <= hi[2]; ++z )
        {
            for ( std::uint32_t y = lo[1]; y <= hi[1]; ++y )
            {
                for ( std::uint32_t x = lo[0]; x <= hi[0]; ++x )
                {
                    function((z * dims[1] + y) * dims[0] + x);
                }
            }
        }
    }

}

    bool StaticCasterGrid::build(std::span<const float> positions, std::size_t cellTarget)
    {
        if ( positions.size() % 9 != 0 )
        {
            log::warning("shadow: a static caster grid needs whole triangles, but {} floats is "
                "not a multiple of 9", positions.size());
            return false;
        }
        for ( std::size_t index = 0; index < positions.size(); index += 3 )
        {
            if ( !finitePosition(&positions[index]) )
            {
                log::warning("shadow: the static caster grid positions contain a non-finite value");
                return false;
            }
        }
        if ( positions.empty() )
        {
            clear();
            return true;
        }
        const std::size_t numTriangles = positions.size() / 9;
        Bounds bounds = {
            { positions[0], positions[1], positions[2] },
            { positions[0], positions[1], positions[2] },
        };
        for ( std::size_t index = 3; index + 2 < positions.size(); index += 3 )
        {
            for ( int axis = 0; axis < 3; ++axis )
            {
                const float value = positions[index + static_cast<std::size_t>(axis)];
                bounds.min[axis] = value < bounds.min[axis] ? value : bounds.min[axis];
                bounds.max[axis] = value > bounds.max[axis] ? value : bounds.max[axis];
            }
        }
        double extent[3] = {}, largestExtent = 0.0;
        for ( int axis = 0; axis < 3; ++axis )
        {
            extent[axis] = static_cast<double>(bounds.max[axis])
                - static_cast<double>(bounds.min[axis]);
            largestExtent = extent[axis] > largestExtent ? extent[axis] : largestExtent;
        }
        const double volume = extent[0] * extent[1] * extent[2];
        const double target = cellTarget == 0 ? 1.0 : static_cast<double>(cellTarget);
        double cellSize = volume > 0.0 && numTriangles > 0
            ? std::cbrt(volume * target / static_cast<double>(numTriangles))
            : 0.0;
        // A flat level has no volume; the largest extent still gives it cells.
        const double minCellSize = std::max(largestExtent / 256.0, 1.0e-4);
        if ( !(cellSize >= minCellSize) || !std::isfinite(cellSize) )
        {
            cellSize = minCellSize;
        }
        cellSize = std::min(cellSize, static_cast<double>(std::numeric_limits<float>::max()));
        // Grow until the cap fits; the floor keeps each axis at 256 or fewer cells.
        std::uint32_t dims[3] = {}, totalCells = 0;
        for ( int attempt = 0; ; ++attempt )
        {
            totalCells = 1;
            for ( int axis = 0; axis < 3; ++axis )
            {
                dims[axis] = cellCount(extent[axis], cellSize);
                totalCells *= dims[axis];
            }
            if ( totalCells <= kMaxCells || attempt >= 256 )
            {
                break;
            }
            const double ratio = static_cast<double>(totalCells) / static_cast<double>(kMaxCells);
            cellSize *= std::max(std::cbrt(ratio) * 1.01, 1.01);
        }
        const float storedCellSize = static_cast<float>(cellSize);
        const std::uint32_t numCells = static_cast<std::uint32_t>(totalCells);
        std::vector<std::uint32_t> counts(numCells, 0);
        for ( std::size_t triangle = 0; triangle < numTriangles; ++triangle )
        {
            std::uint32_t lo[3], hi[3];
            triangleCellRange(positions.data() + triangle * 9, bounds.min, storedCellSize, dims,
                lo, hi);
            forEachCell(lo, hi, dims, [&counts](std::uint32_t cell) { ++counts[cell]; });
        }
        std::vector<std::uint32_t> cellStart(numCells + 1, 0);
        for ( std::uint32_t cell = 0; cell < numCells; ++cell )
        {
            cellStart[cell + 1] = cellStart[cell] + counts[cell];
        }
        std::vector<std::uint32_t> cellTriangles(cellStart[numCells]);
        std::vector<std::uint32_t> cursor(cellStart.begin(), cellStart.end() - 1);
        for ( std::size_t triangle = 0; triangle < numTriangles; ++triangle )
        {
            std::uint32_t lo[3], hi[3];
            triangleCellRange(positions.data() + triangle * 9, bounds.min, storedCellSize, dims,
                lo, hi);
            forEachCell(lo, hi, dims, [&](std::uint32_t cell) {
                cellTriangles[cursor[cell]++] = static_cast<std::uint32_t>(triangle);
            });
        }
        m_positions.assign(positions.begin(), positions.end());
        m_cellStart     = std::move(cellStart);
        m_cellTriangles = std::move(cellTriangles);
        m_bounds        = bounds;
        m_cellSize      = storedCellSize;
        m_dims[0]       = dims[0];
        m_dims[1]       = dims[1];
        m_dims[2]       = dims[2];
        return true;
    }

    void StaticCasterGrid::clear()
    {
        m_positions.clear();
        m_cellStart.clear();
        m_cellTriangles.clear();
        m_bounds   = Bounds{};
        m_cellSize = 0.0f;
        m_dims[0]  = 0;
        m_dims[1]  = 0;
        m_dims[2]  = 0;
    }

    std::size_t StaticCasterGrid::query(const float center[3], float radius,
        std::vector<float>* pOut) const
    {
        if ( pOut == nullptr || m_positions.empty() || m_cellStart.size() < 2 )
        {
            return 0;
        }
        if ( !finitePosition(center) || !std::isfinite(radius) || radius < 0.0f )
        {
            return 0;
        }
        float sphereMin[3], sphereMax[3];
        for ( int axis = 0; axis < 3; ++axis )
        {
            sphereMin[axis] = center[axis] - radius;
            sphereMax[axis] = center[axis] + radius;
            if ( sphereMax[axis] < m_bounds.min[axis] || sphereMin[axis] > m_bounds.max[axis] )
            {
                return 0;
            }
        }
        std::uint32_t lo[3], hi[3];
        for ( int axis = 0; axis < 3; ++axis )
        {
            lo[axis] = cellIndex(sphereMin[axis], m_bounds.min[axis], m_cellSize, m_dims[axis]);
            hi[axis] = cellIndex(sphereMax[axis], m_bounds.min[axis], m_cellSize, m_dims[axis]);
        }
        std::vector<std::uint32_t> candidates;
        forEachCell(lo, hi, m_dims, [&](std::uint32_t cell) {
            const std::uint32_t begin = m_cellStart[cell];
            const std::uint32_t end   = m_cellStart[cell + 1];
            candidates.insert(candidates.end(), m_cellTriangles.begin() + begin,
                m_cellTriangles.begin() + end);
        });
        std::sort(candidates.begin(), candidates.end());
        candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());
        const double radiusSquared = static_cast<double>(radius) * static_cast<double>(radius);
        std::size_t appended = 0;
        for ( const std::uint32_t triangle : candidates )
        {
            const float* vertex = m_positions.data() + static_cast<std::size_t>(triangle) * 9;
            // Zero-init: every reachable path of closestPointOnTriangle writes all three
            // coordinates (build() rejects non-finite positions), but GCC cannot prove that.
            float closest[3] = {};
            closestPointOnTriangle(vertex, vertex + 3, vertex + 6, center, closest);
            const double dx = static_cast<double>(closest[0]) - static_cast<double>(center[0]);
            const double dy = static_cast<double>(closest[1]) - static_cast<double>(center[1]);
            const double dz = static_cast<double>(closest[2]) - static_cast<double>(center[2]);
            if ( dx * dx + dy * dy + dz * dz > radiusSquared )
            {
                continue;
            }
            for ( int value = 0; value < 9; ++value )
            {
                pOut->push_back(vertex[value]);
            }
            ++appended;
        }
        return appended;
    }

    std::size_t StaticCasterGrid::numTriangles() const
    {
        return m_positions.size() / 9;
    }

    Bounds StaticCasterGrid::bounds() const
    {
        return m_bounds;
    }

}
