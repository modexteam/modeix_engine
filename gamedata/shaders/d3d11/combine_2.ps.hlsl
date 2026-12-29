#include "common.hlsli"
#include "mblur.hlsli"
#include "dof.hlsli"
#include "neutral_filmic.hlsli"

uniform float4 modeix_hdr_options; // exposure EV, neutral filmic switch

Texture3D s_lut;

float3 main(v2p_aa_AA I) : SV_Target
{
    float3 Color = max(0.0f, dof(I.Tex0));
    float4 Bloom = s_bloom.Sample(smp_rtlinear, I.Tex0);

#ifdef USE_CGIM_BLOOM_TWEAK
	Bloom = BrokeBloom(Bloom);
#endif
	
    float Scale = s_tonemap.Sample(smp_nofilter, float2(0.5f, 0.5f)).x;
    Scale *= exp2(modeix_hdr_options.x);
    if (modeix_hdr_options.y > 0.5f)
    {
        // The existing bloom buffer is display-encoded; convert its positive
        // contribution back before adding it to the exposed scene.
        const float3 glare = PushGamma(max(Bloom.rgb * Bloom.a, 0.0f));
        Color = PopGamma(modeix_neutral_filmic(Color * Scale + glare));
    }
    else
    {
        Color = combine_bloom(tonemap(Color, Scale), Bloom).xyz;
#ifdef USE_CGIM_COLOR_TWEAK
        Color = Uncharted2Tonemap(Color);
#endif
    }
	
#ifdef USE_LUT_TEXTURE
 	Color = s_lut.Sample(smp_rtlinear, saturate(Color)).xyz;
#endif

	return Color;
}

