// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Helpers for PointShadowMaps::record(), kept apart so the record logic stays
// readable.

#include "PointShadowMapsInternal.h"

#include <babylon/shadow/StaticCasterSet.h>

#include <babylon/render/Buffer.h>
#include <babylon/render/Device.h>

#include <babylon/log/Log.h>

#include <algorithm>
#include <cstdint>
#include <limits>

namespace babylon::shadow::pointdetail
{

    bool isIdentity(const Matrix4& matrix)
    {
        const Matrix4 identityMatrix = identity();
        for ( int index = 0; index < 16; ++index )
        {
            if ( matrix.m[index] != identityMatrix.m[index] )
            {
                return false;
            }
        }
        return true;
    }

    bool failRecord(bool& failureWarned, bool& valid, const char* reason)
    {
        if ( !failureWarned )
        {
            log::warning("shadow: point record: {}", reason);
            failureWarned = true;
        }
        valid = false;
        return false;
    }

    const char* batchError(const CasterBatch& batch)
    {
        if ( batch.fitOnly )
        {
            return "a fit-only caster batch is not allowed for a point light";
        }
        if ( batch.pStatic != nullptr )
        {
            if ( batch.pPositions != nullptr )
            {
                return "a static caster batch also has positions";
            }
            if ( batch.pStatic->numVertices() != 0 && batch.pStatic->buffer().isNull() )
            {
                return "a static caster set has no buffer";
            }
            return nullptr;
        }
        if ( batch.numVertices != 0 && batch.pPositions == nullptr )
        {
            return "a caster batch has no positions";
        }
        return nullptr;
    }

    bool ensureVertexCapacity(render::Device& device, render::BufferHandle& buffer,
        std::uint64_t& capacity, std::uint64_t bytes)
    {
        if ( !buffer.isNull() && capacity >= bytes )
        {
            return true;
        }

        const std::uint64_t maxBytes = device.info().limits.maxBufferSize;
        if ( bytes > maxBytes || bytes > std::numeric_limits<std::uint32_t>::max() )
        {
            return false;
        }

        std::uint64_t wanted = capacity;
        if ( wanted < kInitialVertexBytes )
        {
            wanted = std::min(kInitialVertexBytes, maxBytes);
        }
        while ( wanted < bytes )
        {
            wanted = wanted > maxBytes / 2 ? bytes : wanted * 2;
        }
        if ( wanted > maxBytes )
        {
            wanted = bytes;
        }

        if ( !buffer.isNull() )
        {
            device.destroyBuffer(buffer);
            buffer = {};
            capacity = 0;
        }

        buffer = device.createBuffer(render::BufferDesc{ static_cast<std::uint32_t>(wanted),
            render::BufferUsage::Vertex });
        if ( buffer.isNull() )
        {
            return false;
        }
        capacity = wanted;
        return true;
    }

}
