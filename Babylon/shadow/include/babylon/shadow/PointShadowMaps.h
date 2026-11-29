// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <babylon/shadow/DirectionalShadowMap.h>
#include <babylon/shadow/ShadowMath.h>

#include <babylon/render/Handle.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

namespace babylon::render
{
    class CommandList;
    class Device;
}

namespace babylon::shadow
{

    // The number of point lights PointShadowMaps renders in one frame, and the
    // six cube faces each one gets. The faces of slot s are layers
    // s * kPointShadowFaces + face of one 2D array texture.
    inline constexpr std::size_t kMaxPointShadowLights = 4;
    inline constexpr std::size_t kPointShadowFaces = 6;
    inline constexpr std::size_t kPointShadowLayers = kMaxPointShadowLights * kPointShadowFaces;

    // How PointShadowMaps is made.
    struct PointShadowMapsDesc
    {
        std::uint32_t faceSize = 512;        // square face, 64..2048
        float depthBiasConstant = 1.0f;      // pipeline depth bias for casters
        float depthBiasSlope = 1.5f;

        // The near plane of every face, in view units, > 0 and less than any
        // light's farRadius. A caster closer to the light than this is clipped.
        float nearPlane = 0.005f;
    };

    // One shadowed point light for this frame. position is in the same view
    // space the caster batches' toView transforms map into. The light's six
    // faces reach from desc.nearPlane to farRadius; a receiver at or beyond
    // farRadius is outside the map and reads as lit.
    //
    // ignoreRadius: caster surface within this distance of the light is not
    // drawn into this light's faces (a per-fragment discard, so it applies to
    // static batches too), so the hand that holds a light does not swallow
    // it while the rest of the arm still casts. 0 draws every caster. Must be
    // >= 0 and less than farRadius.
    //
    // extraCasters: casters drawn into this light only, after the shared ones
    // (typically the static level triangles near this light, culled by
    // StaticCasterGrid). The spans must stay valid until record() returns.
    struct PointLightShadowDesc
    {
        float position[3] = { 0.0f, 0.0f, 0.0f };
        float farRadius = 1.0f;
        float ignoreRadius = 0.0f;
        std::span<const CasterBatch> extraCasters;
    };

    // The data a receive shader needs to sample the maps, laid out for one
    // uniform block (std140-compatible: every member is a float4 or a
    // row-major float4x4, matching shadow::Matrix4). Filled by uniforms().
    //
    // HLSL mirror (a receive shader declares exactly this, in this order):
    //
    //   cbuffer PointShadows
    //   {
    //       row_major float4x4 gViewToFaceTexture[24]; // [slot * 6 + face]: view -> homogeneous (u, v, depth) * w
    //       row_major float4x4 gViewToFaceAxes;        // rotation part: view direction -> face-axes direction
    //       float4 gLightPositionFar[4];               // [slot]: xyz view position, w farRadius
    //       float4 gParams;                            // x 1 / faceSize, y numSlots, zw 0
    //   };
    //
    // Face selection: d = mul(gViewToFaceAxes, float4(p - light, 0)).xyz; the
    // face is the major axis of d, in the order +X, -X, +Y, -Y, +Z, -Z
    // (pointFaceOf()). The receiver then projects p with that face's matrix,
    // divides xyz by w (the matrix is a perspective projection) and compares
    // against layer slot * 6 + face with compareSampler(). The
    // texture coordinates are inside 0..1 for every p that pointFaceOf()
    // assigns to the face; a receiver should clamp its PCF taps to the face.
    struct PointShadowUniforms
    {
        Matrix4 viewToFaceTexture[kPointShadowLayers];
        Matrix4 viewToFaceAxes;
        float lightPositionFar[kMaxPointShadowLights][4];
        float params[4];
    };

    // Depth cube maps for up to kMaxPointShadowLights point lights, all six
    // faces of every light in one 2D array texture (no cube textures needed).
    // open() makes the array (D32F, else D24S8, DepthTarget|Sampled), the
    // depth-only caster pipeline, the comparison sampler and the vertex
    // buffer. record() renders each light's six faces from the shared casters
    // plus that light's extra casters. Receivers sample texture() with
    // compareSampler() as PointShadowUniforms describes.
    //
    // Face axes: without setViewToWorld() the faces are aligned with the view
    // axes, so a turning camera turns the faces with it. With it, the faces are
    // aligned with the world axes and stay put as the camera turns; positions
    // are still passed in view space.
    //
    // Borrows the device, which must outlive it and must already be open for
    // drawing. Not thread-safe.
    class PointShadowMaps
    {
    public:
        explicit PointShadowMaps(render::Device& device);
        ~PointShadowMaps();                  // calls close()
        PointShadowMaps(const PointShadowMaps&) = delete;
        PointShadowMaps& operator=(const PointShadowMaps&) = delete;

        // Makes the resources. False and one warning when a desc value is out
        // of range or a resource can't be made; the object is then closed.
        [[nodiscard]] bool open(const PointShadowMapsDesc& desc);

        // Destroys every resource; a safe no-op when not open.
        void close();

        bool isOpen() const;

        // Records the shadow passes for this frame into list (outside a pass).
        // lights.size() is 1..kMaxPointShadowLights; light i uses slot i and
        // its six layers. Every light's faces are cleared to 1, then the drawn
        // casters (shared casters, then its extraCasters) are drawn depth-only,
        // discarding caster fragments within its ignoreRadius. Per-frame vertices are
        // uploaded once per record() into one growing vertex buffer (streamed
        // with updateBuffer); static batches draw from their own buffers.
        // Layers of unused slots keep undefined contents and must not be
        // sampled. Fit-only batches are rejected (a point light needs no fit).
        //
        // Returns false and records nothing (one warning only when it starts
        // failing) when not open, the list is inside a pass, lights is empty or
        // too long, a light is invalid (non-finite position, farRadius <=
        // desc.nearPlane, ignoreRadius < 0 or >= farRadius) or a batch is
        // malformed. isValid() is then false until the next successful record.
        // A frame with no casters at all still succeeds (cleared faces).
        [[nodiscard]] bool record(render::CommandList& list,
            std::span<const PointLightShadowDesc> lights,
            std::span<const CasterBatch> sharedCasters);

        // Aligns the faces with the world axes, as DirectionalShadowMap's
        // setViewToWorld(). viewToWorld must be affine (w = 1); only its
        // rotation part is used. Takes effect at the next record().
        void setViewToWorld(const Matrix4& viewToWorld);

        // Returns to view-aligned faces. A safe no-op when not world-anchored.
        void clearViewToWorld();

        bool isValid() const;                         // last record() succeeded
        std::size_t numSlots() const;                 // lights in the last successful record(), else 0
        render::TextureHandle texture() const;        // the 2D array of depth faces
        render::SamplerHandle compareSampler() const; // linear comparison sampler (LessOrEqual), clamp
        std::uint32_t faceSize() const;

        // Fills out with the matrices and parameters of the last successful
        // record(). Slots past numSlots() are zero. False (out untouched) when
        // isValid() is false.
        bool uniforms(PointShadowUniforms* pOut) const;

    private:
        struct Impl;
        render::Device& m_device;
        std::unique_ptr<Impl> m_impl; // resources and the last record()'s matrices
    };

}
