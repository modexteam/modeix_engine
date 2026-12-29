/*
        Guided GTAO filter

        References:
        - https://bartwronski.com/2019/09/22/local-linear-models-guided-filter/

        Author:
        - LVutner

        The packed depth/visibility gathers are retained. The reconstruction
        rejects taps across depth edges rather than fitting one model through
        foreground, background and sky.

        ---IX-Ray Engine---
*/

#include "common.hlsli"

struct PSInput
{
    float4 hpos : SV_POSITION;
    float4 texcoord : TEXCOORD0;
};

Texture2D<uint> t_gtao_packed;

float4 gtao_filter_params; // inverse buffer size, world radius, intensity

float main(PSInput I) : SV_Target
{
    const int2 pixel = int2(I.hpos.xy);
    const uint center = t_gtao_packed.Load(int3(pixel, 0));
    const float centerDepth = f16tof32(center & 0x0000ffff);
    if (centerDepth <= 0.0f || centerDepth >= 60.0f)
        return 1.0f;

    const float centerAO = f16tof32(center >> 16);
    const float2 gatherUV = (float2(pixel) + 1.0f) * gtao_filter_params.xy;
    const float depthWindow = 0.25f * gtao_filter_params.z + min(centerDepth * 0.0125f, 0.35f);
    const float invWindow = rcp(depthWindow);
    float weightSum = 4.0f;
    float aoSum = centerAO * weightSum;

    [loop]
    for (int i = -3; i <= 3; i += 2)
    {
        [loop]
        for (int j = -3; j <= 3; j += 2)
        {
            const uint4 tap = t_gtao_packed.Gather(smp_nofilter, gatherUV, int2(i, j));
            const float4 depth = f16tof32(tap & 0x0000ffff);
            const float4 ao = f16tof32(tap >> 16);
            float4 weight = saturate(1.0f - abs(depth - centerDepth) * invWindow);
            weight *= weight * step(0.0001f, depth);
            aoSum += dot(ao, weight);
            weightSum += dot(weight, (1.0f).xxxx);
        }
    }

    return lerp(1.0f, saturate(aoSum / weightSum), gtao_filter_params.w);
}
