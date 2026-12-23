// 9 texel gaussian with 5 bilinear fetches, direction in r11_step.xy
uniform sampler2D s_image;
uniform float4 r11_step;

float4 main(float2 tc : TEXCOORD0) : COLOR
{
    float2 d1 = r11_step.xy * 1.3846154f;
    float2 d2 = r11_step.xy * 3.2307692f;
    float3 c = tex2D(s_image, tc).rgb * 0.2270270f;
    c += (tex2D(s_image, tc + d1).rgb + tex2D(s_image, tc - d1).rgb) * 0.3162162f;
    c += (tex2D(s_image, tc + d2).rgb + tex2D(s_image, tc - d2).rgb) * 0.0702703f;
    return float4(c, 1.0f);
}
