// R1.1 final image
uniform sampler2D s_image;
uniform sampler2D s_bloom;
uniform float4 r11_step;   // xy = texel size of the scene
uniform float4 r11_params; // x = bloom, y = sharpen, z = vignette

float4 main(float2 tc : TEXCOORD0) : COLOR
{
    // sharpening: difference with the 4 neighbours, limited to avoid halos
    float3 c = tex2D(s_image, tc).rgb;
    float3 n = tex2D(s_image, tc + float2(r11_step.x, 0)).rgb;
    n += tex2D(s_image, tc - float2(r11_step.x, 0)).rgb;
    n += tex2D(s_image, tc + float2(0, r11_step.y)).rgb;
    n += tex2D(s_image, tc - float2(0, r11_step.y)).rgb;
    c = saturate(c + clamp((c - n * 0.25f) * r11_params.y, -0.08f, 0.08f));

    // bloom is added with "screen" blending, so it cannot clip
    float3 bloom = saturate(tex2D(s_bloom, tc).rgb * r11_params.x);
    c = 1.0f - (1.0f - c) * (1.0f - bloom);

    // filmic S-curve: deeper shadows, soft highlights
    c = lerp(c, c * c * (3.0f - 2.0f * c), 0.3f);
    c = c * 1.06f + 0.008f;

    // split toning: cold shadows, warm highlights
    float luma = dot(c, float3(0.299f, 0.587f, 0.114f));
    c *= lerp(float3(0.90f, 1.00f, 1.14f), float3(1.08f, 1.01f, 0.90f), saturate(luma * 1.8f));
    c = lerp(luma.xxx, c, 1.08f);

    // vignette
    float2 p = tc - 0.5f;
    c *= 1.0f - r11_params.z * saturate(dot(p, p) * 2.2f - 0.15f);

    // dither against banding in dark gradients
    float noise = frac(sin(dot(tc, float2(12.9898f, 78.233f))) * 43758.5453f);
    c += (noise - 0.5f) / 255.0f;

    return float4(saturate(c), 1.0f);
}
