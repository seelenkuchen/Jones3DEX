// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <babylon/shadow/PointShadowMaps.h>

#include <babylon/render/Handle.h>

#include <cstdint>

namespace babylon::render
{
    class Device;
}

namespace babylon::shadow::pointdetail
{

    // The vertex buffer starts with room for 1024 caster vertices and grows
    // by doubling.
    inline constexpr std::uint64_t kInitialVertexBytes = 1024ull * 3ull * sizeof(float);

    // The caster vertex uniform: toFaceClip maps the batch's positions to the
    // face's clip space, toView maps them to view space, and
    // lightAndIgnore.xyz is the light in view space with w = ignoreRadius.
    struct CasterUniforms
    {
        Matrix4 toFaceClip;
        Matrix4 toView;
        float lightAndIgnore[4];
    };

    // True when the batch needs no transform. Passing the face clip directly
    // keeps its exact bits, which a multiply by identity would change for a
    // signed zero.
    bool isIdentity(const Matrix4& matrix);

    // Sets the record state false and logs reason only when it was not
    // already failing.
    bool failRecord(bool& failureWarned, bool& valid, const char* reason);

    // The reason a caster batch is malformed, or null when it is well formed.
    const char* batchError(const CasterBatch& batch);

    // Grows the shared vertex buffer to at least bytes, or returns false when
    // the device can't hold it.
    bool ensureVertexCapacity(render::Device& device, render::BufferHandle& buffer,
        std::uint64_t& capacity, std::uint64_t bytes);

}
