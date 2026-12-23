#include "common.hlsli"

float4 main(float2 uv : TEXCOORD0, float light : TEXCOORD1) : COLOR
{
    float4 base = tex2D(s_base, uv);
    clip(base.a - 0.25);
    return float4(base.rgb * light, 1.0);
}
