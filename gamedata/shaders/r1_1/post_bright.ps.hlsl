// R1.1 bloom: 4x4 box downsample (4 bilinear taps) and keep only the bright part
uniform sampler2D s_image;
uniform float4 r11_step; // xy = texel size of the source

float4 main(float2 tc : TEXCOORD0) : COLOR
{
    float3 c = tex2D(s_image, tc + float2(-r11_step.x, -r11_step.y)).rgb;
    c += tex2D(s_image, tc + float2(r11_step.x, -r11_step.y)).rgb;
    c += tex2D(s_image, tc + float2(-r11_step.x, r11_step.y)).rgb;
    c += tex2D(s_image, tc + float2(r11_step.x, r11_step.y)).rgb;
    c *= 0.25f;

    float luma = dot(c, float3(0.299f, 0.587f, 0.114f));
    float k = saturate((luma - 0.55f) * 2.5f);
    return float4(c * k * k, 1.0f);
}
