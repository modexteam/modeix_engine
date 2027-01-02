#include "common.hlsli"

uniform float4 MiddleGray;
uniform float4 modeix_eye_adaptation; // enable, seconds, dark rate, bright rate

float sample(float2 tc)
{
    float4 data = s_image.Sample(smp_rtlinear, tc);
    return dot(data, 0.25f);
}

float4 main(p_filter I) : SV_Target
{
    // sample
    float4 accum0;
    accum0.x = sample(I.Tex0.xy);
    accum0.y = sample(I.Tex1.xy);
    accum0.z = sample(I.Tex2.xy);
    accum0.w = sample(I.Tex3.xy);

    float4 accum1;
    accum1.x = sample(I.Tex4.xy);
    accum1.y = sample(I.Tex5.xy);
    accum1.z = sample(I.Tex6.xy);
    accum1.w = sample(I.Tex7.xy);

    float4 accum2;
    accum2.x = sample(I.Tex0.wz);
    accum2.y = sample(I.Tex1.wz);
    accum2.z = sample(I.Tex2.wz);
    accum2.w = sample(I.Tex3.wz);

    float4 accum3;
    accum3.x = sample(I.Tex4.wz);
    accum3.y = sample(I.Tex5.wz);
    accum3.z = sample(I.Tex6.wz);
    accum3.w = sample(I.Tex7.wz);

    // perform accumulation
    float4 final;
	
    final.x = dot(accum0, 0.25f);
    final.y = dot(accum1, 0.25f);
    final.z = dot(accum2, 0.25f);
    final.w = dot(accum3, 0.25f);

    float result = dot(final, 0.25f);
	
	result = PushGamma(result);

    // OK
    float scale = MiddleGray.x / (result * MiddleGray.y + MiddleGray.z);
    float scale_prev = s_tonemap.Sample(smp_nofilter, I.Tex0.xy).x;
    if (modeix_eye_adaptation.x > 0.5f)
    {
        // Integrate exposure in stops. Dark scenes require increasing gain.
        const float target = log2(clamp(scale, 0.125f, 8.0f));
        const float previous = log2(clamp(scale_prev, 0.125f, 8.0f));
        const float rate = target > previous ? modeix_eye_adaptation.z : modeix_eye_adaptation.w;
        const float dt = clamp(modeix_eye_adaptation.y, 0.0f, 0.25f);
        const float weight = 1.0f - exp(-rate * dt);
        return exp2(lerp(previous, target, weight));
    }
    return lerp(scale_prev, scale, MiddleGray.w);
}

