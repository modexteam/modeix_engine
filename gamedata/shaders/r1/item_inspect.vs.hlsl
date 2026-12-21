#include "common.hlsli"
#include "skin.hlsli"

struct inspect_vertex
{
    float4 position : POSITION;
    float2 uv : TEXCOORD0;
    float light : TEXCOORD1;
};

inspect_vertex _main(v_model v)
{
    inspect_vertex o;
    o.position = mul(m_WVP, v.pos);
    o.uv = v.tc.xy;
    float3 n = normalize(mul((float3x3)m_W, v.norm.xyz));
    o.light = 0.38 + 0.62 * saturate(dot(n, float3(0.0, 0.94, -0.342)));
    return o;
}

#define SKIN_VF inspect_vertex
#include "skin_main.hlsli"
