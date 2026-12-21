#include "common.hlsli"

float4 main(float2 uv : TEXCOORD0, float light : TEXCOORD1) : SV_Target
{
    float4 base = s_base.Sample(smp_base, uv);
    clip(base.a - 0.25);
    return float4(base.rgb * light, 1.0);
}
