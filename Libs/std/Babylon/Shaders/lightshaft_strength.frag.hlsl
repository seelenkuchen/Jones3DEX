// Added: the strength pass of stdRenderBabylon's light-shaft stage (M9.16), used with
// present.vert.hlsl. Written for this project. It turns the 1 x 1 centroid's mean mask weight into
// a strength (0 with no sky visible, 1 from the full-coverage threshold up) and smooths it against
// the previous frame over about 0.3 s of game time, so the shafts fade instead of popping as the
// sky enters or leaves the view. It also measures the lens-flare visibility: the half-res mask's
// alpha (1 on any sky pixel, regardless of brightness) is averaged around the centroid with a
// heavier centre tap and 12 fixed ring taps, then smoothed with the same blend into the output's
// green channel. When a light position exists and the previous red strength is <= 1e-3 (no flare
// was visible), visibility takes the new target directly rather than smoothing stale green. No
// light position keeps the previous green, or 0 on a snap.
//
// Fragment texture slot 0 is the centroid (x: mean weight), slot 1 the previous smoothed strength
// (x red, y green visibility) and slot 2 the half-res sky mask (alpha: isSky, linear sampler).
// Uniform block 0: gStrength x the blend to the new value (1 snaps), y and z the red coverage
// thresholds; gVisibility x the mask tap radius as a fraction of the screen height, y the screen
// aspect, z and w the visibility coverage thresholds.

Texture2D<float4> gCentroid : register(t0, space2);
SamplerState gCentroidSampler : register(s0, space2);
Texture2D<float4> gPrevious : register(t1, space2);
SamplerState gPreviousSampler : register(s1, space2);
Texture2D<float4> gMask : register(t2, space2);
SamplerState gMaskSampler : register(s2, space2);

cbuffer LightShaftStrength : register(b0, space3)
{
    float4 gStrength;   // x: blend; y: min coverage; z: full coverage
    float4 gVisibility; // x: mask radius; y: aspect; z: visibility min; w: visibility full
};

float4 main(float2 uv : TEXCOORD0) : SV_Target0
{
    const float4 centroidSample = gCentroid.SampleLevel(gCentroidSampler, uv, 0);
    const float coverage = centroidSample.x;
    const float target = smoothstep(gStrength.y, max(gStrength.z, gStrength.y + 1.0e-6), coverage);
    const float4 previousSample = gPrevious.SampleLevel(gPreviousSampler, uv, 0);
    const float previous = previousSample.x;
    // The first frame's previous target is uninitialised; a lerp could carry its bytes into the
    // result as NaN even at blend 1, so snap explicitly when the blend is at or past one.
    const float blend = saturate(gStrength.x);
    const float smoothed = blend >= 1.0 ? target : lerp(previous, target, blend);

    float visibility = 0.0;
    if ( coverage > 1.0e-6 )
    {
        const float2 light = centroidSample.yz / coverage;
        const float aspectX = max(gVisibility.y, 1.0e-4);
        const float radius = gVisibility.x;
        float maskSum = gMask.SampleLevel(gMaskSampler, saturate(light), 0).a * 4.0;
        for ( int i = 0; i < 4; ++i )
        {
            const float angle = 6.28318530718 * ((float)i / 4.0);
            const float2 offset = float2(cos(angle), sin(angle)) * (radius / 3.0);
            const float2 tapUv = saturate(light + float2(offset.x / aspectX, offset.y));
            maskSum += gMask.SampleLevel(gMaskSampler, tapUv, 0).a;
        }
        for ( int i = 0; i < 8; ++i )
        {
            const float angle = 6.28318530718 * ((float)i / 8.0);
            const float2 offset = float2(cos(angle), sin(angle)) * radius;
            const float2 tapUv = saturate(light + float2(offset.x / aspectX, offset.y));
            maskSum += gMask.SampleLevel(gMaskSampler, tapUv, 0).a;
        }
        const float targetVisibility = smoothstep(gVisibility.z,
            max(gVisibility.w, gVisibility.z + 1.0e-6), maskSum / 16.0);
        visibility = ( blend >= 1.0 || previous <= 1.0e-3 ) ? targetVisibility
            : lerp(previousSample.y, targetVisibility, blend);
    }
    else if ( blend < 1.0 )
    {
        visibility = previousSample.y;
    }
    return float4(smoothed, visibility, 0.0, 1.0);
}
