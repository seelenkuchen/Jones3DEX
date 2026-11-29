// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Depth-only point caster: transforms a position into one cube face's clip
// space. The uniforms are the face clip times the batch's view transform and
// the batch's view transform, both row-major, matching shadow::Matrix4
// (m[row * 4 + column]); mul(M, v) applies it to the column vector.
// gLightAndIgnore.xyz is the light in view space, w the ignore radius.

struct Input
{
    [[vk::location(0)]] float3 position : TEXCOORD0;
};

struct Output
{
    float4 position : SV_Position;
    float3 relative : TEXCOORD0;
    float ignoreRadius : TEXCOORD1;
};

cbuffer PointCasterTransform : register(b0, space1)
{
    row_major float4x4 gToFaceClip;
    row_major float4x4 gToView;
    float4 gLightAndIgnore;
};

Output main(Input input)
{
    Output output;
    const float4 viewPosition = mul(gToView, float4(input.position, 1.0));
    output.position = mul(gToFaceClip, float4(input.position, 1.0));
    output.relative = viewPosition.xyz - gLightAndIgnore.xyz;
    output.ignoreRadius = gLightAndIgnore.w;
    return output;
}
