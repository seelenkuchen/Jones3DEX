// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Test shader: picks the cube face of a receiver's view position with the
// pointFaceOf() rule, projects it with that face's matrix and samples the
// depth array. White is lit, black is blocked.

cbuffer PointShadows : register(b0, space3)
{
    row_major float4x4 gViewToFaceTexture[24];
    row_major float4x4 gViewToFaceAxes;
    float4 gLightPositionFar[4];
    float4 gParams;
};

Texture2DArray<float> gPointShadowMap : register(t0, space2);
SamplerComparisonState gPointShadowSampler : register(s0, space2);

float4 main(float3 viewPosition : TEXCOORD0) : SV_Target0
{
    const float3 lightPosition = gLightPositionFar[0].xyz;
    const float3 d = mul(gViewToFaceAxes,
        float4(viewPosition - lightPosition, 0.0)).xyz;
    const float3 magnitude = abs(d);

    uint face;
    if ( magnitude.x >= magnitude.y && magnitude.x >= magnitude.z )
    {
        face = d.x >= 0.0 ? 0 : 1;
    }
    else if ( magnitude.y >= magnitude.z )
    {
        face = d.y >= 0.0 ? 2 : 3;
    }
    else
    {
        face = d.z >= 0.0 ? 4 : 5;
    }

    const float4 projected = mul(gViewToFaceTexture[face],
        float4(viewPosition, 1.0));
    const float3 coord = projected.xyz / projected.w;
    const float lit = gPointShadowMap.SampleCmpLevelZero(gPointShadowSampler,
        float3(coord.xy, (float)face), coord.z);
    return float4(lit, lit, lit, 1.0);
}
