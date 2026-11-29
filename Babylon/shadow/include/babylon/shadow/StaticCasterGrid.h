// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <babylon/shadow/ShadowMath.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace babylon::shadow
{

    // A uniform grid over a static triangle list (three float3 world-space
    // positions per triangle, the layout StaticCasterSet::upload() takes), for
    // finding the triangles near a point light on the CPU. Build it once per
    // level from the same positions; query() then returns the triangles that
    // touch a sphere, so a point light draws only the level geometry within
    // its reach instead of the whole set.
    //
    // CPU only: no device, no GPU resources. Not thread-safe while build() or
    // clear() runs; query() may run from several threads at once otherwise.
    class StaticCasterGrid
    {
    public:
        StaticCasterGrid() = default;

        // Replaces the grid with one over positions. positions.size() must be
        // a multiple of 9; an empty span clears the grid. The cell size is
        // chosen from the bounds and the triangle count (about cellTarget
        // triangles a cell on average), and the cell count is capped so the
        // grid stays small for a sprawling level. Copies what it needs: the
        // span may be freed after the call. False and one warning when the size
        // isn't a multiple of 9 or a position is non-finite; the previous grid
        // is then kept.
        [[nodiscard]] bool build(std::span<const float> positions, std::size_t cellTarget = 32);

        // Empties the grid; a safe no-op when empty.
        void clear();

        // Appends to pOut the nine floats of every triangle whose closest point
        // is within radius of center (world space), each triangle once per
        // call, in ascending triangle order. Leaves pOut's existing contents.
        // Returns the number of triangles appended: 0 for an empty grid, a
        // non-finite center, a negative or non-finite radius, or a sphere that
        // misses every triangle.
        std::size_t query(const float center[3], float radius, std::vector<float>* pOut) const;

        std::size_t numTriangles() const;
        Bounds bounds() const;                // all zero when empty

    private:
        std::vector<float> m_positions;       // the triangles, 9 floats each
        std::vector<std::uint32_t> m_cellStart; // per cell: first index into m_cellTriangles, plus one end entry
        std::vector<std::uint32_t> m_cellTriangles;
        Bounds m_bounds{};
        float m_cellSize = 0.0f;
        std::uint32_t m_dims[3] = { 0, 0, 0 };
    };

}
