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
    // Camera-space studio rig: key, fill and rear rim.
    float key = saturate(dot(n, float3(-0.48, 0.64, -0.60)));
    float fill = saturate(dot(n, float3(0.80, 0.0, -0.60)));
    float rim = saturate(dot(n, float3(0.36, 0.48, 0.80)));
    o.light = 0.24 + 0.70 * key + 0.34 * fill + 0.40 * rim;
    return o;
}

#define SKIN_VF inspect_vertex
#include "skin_main.hlsli"
