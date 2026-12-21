#include "common.hlsli"
#include "skin.hlsli"

struct inspect_vertex
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float light : TEXCOORD1;
};

inspect_vertex _main(v_model v)
{
    inspect_vertex o;
    o.position = mul(m_WVP, v.P);
    o.uv = v.tc.xy;
    float3 n = normalize(mul((float3x3)m_W, v.N.xyz));
    o.light = 0.38 + 0.62 * saturate(dot(n, float3(0.0, 0.94, -0.342)));
    return o;
}

#if defined(SKIN_0)
inspect_vertex main(v_model_skinned_0 v) { return _main(skinning_0(v)); }

#elif defined(SKIN_1)
inspect_vertex main(v_model_skinned_1 v) { return _main(skinning_1(v)); }

#elif defined(SKIN_2)
inspect_vertex main(v_model_skinned_2 v) { return _main(skinning_2(v)); }

#elif defined(SKIN_3)
inspect_vertex main(v_model_skinned_3 v) { return _main(skinning_3(v)); }

#elif defined(SKIN_4)
inspect_vertex main(v_model_skinned_4 v) { return _main(skinning_4(v)); }

#else
inspect_vertex main(v_model v) { return _main(v); }
#endif
