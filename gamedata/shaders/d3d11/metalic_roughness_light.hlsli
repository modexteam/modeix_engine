#ifndef metalic_roughness_light_h_ixray_included
#define metalic_roughness_light_h_ixray_included

#include "common.hlsli"

float DistributionGGX(float NdotH, float Roughness)
{
    float Alpha = Roughness * Roughness;
    float AlphaTwo = Alpha * Alpha;

    float AlphaTwoInv = AlphaTwo - 1.0f;

    float Divider = NdotH * NdotH * AlphaTwoInv + 1.0f;
    return AlphaTwo * rcp(Divider * Divider);
}

// Simple GSC - like attention
float ComputeLightAttention(float3 PointToLight, float MinAttention)
{
    return saturate(1.0f - dot(PointToLight, PointToLight) * MinAttention);
}

float GeometrySmithD(float NdotL, float NdotV, float Roughness)
{
    float R = Roughness + 1.0f;
    float K = R * R * 0.125f;
    float InvK = 1.0f - K;

    float DivGGXL = 1.0f * rcp(K + NdotL * InvK);
    float DivGGXV = 1.0f * rcp(K + NdotV * InvK);

    return 0.25f * DivGGXL * DivGGXV;
}

float3 FresnelSchlick(float3 F, float NdotV)
{
    return F + (1.0f - F) * pow(1.0f - NdotV, 5.0f);
}

float3 DirectLight(float4 Radiance, float3 Light, float3 Normal, float3 View, float3 Color, float Metalness, float Roughness, float3 F0 = 0.04f)
{
#ifndef USE_LEGACY_LIGHT
    const float3 Sum = Light + View;
    const float3 Half = Sum * rsqrt(max(dot(Sum, Sum), 1.0e-8f));
    const float NdotL = saturate(-dot(Normal, Light));
    const float NdotH = saturate(-dot(Normal, Half));

    const float NdotV = saturate(-dot(Normal, View));
    const float HdotV = saturate(dot(Half, View));
    const float rough = clamp(Roughness, 0.08f, 1.0f);
    const float alpha = rough * rough;
    const float a2 = alpha * alpha;
    const float metal = saturate(Metalness);
    const float3 albedo = saturate(Color);

    // Stable GGX denominator near NdotH == 1. The shared 1/pi factor
    // is folded into the existing sun/light calibration, as before.
    const float n2 = NdotH * NdotH;
    const float d = (1.0f - n2) + n2 * a2;
    const float D = a2 / (d * d);
    // Height-correlated Smith visibility (G / (4 * NdotL * NdotV)).
    const float gv = NdotL * sqrt(a2 + (1.0f - a2) * NdotV * NdotV);
    const float gl = NdotV * sqrt(a2 + (1.0f - a2) * NdotL * NdotL);
    const float visibility = 0.5f / max(gv + gl, 1.0e-5f);
    const float3 F = FresnelSchlick(lerp(saturate(F0), albedo, metal), HdotV);
    const float3 diffuse = albedo * (1.0f - metal) * (1.0f - F);
    return PushGamma(Radiance.xyz) * NdotL * (diffuse + D * visibility * F);
#else
    float3 Half = normalize(Light + View);
    float NdotL = max(0.0f, -dot(Normal, Light));
    float NdotH = max(0.0f, -dot(Normal, Half));
    float2 Material = s_material.SampleLevel(smp_material, float3(NdotL, NdotH, Metalness), 0).xy;
    return Radiance.xyz * (Material.x * Color.xyz + Material.y * Roughness.x * Radiance.w);
#endif
}

float3 SimpleTranslucency(float3 Radiance, float3 Light, float3 Normal)
{
	float NdotL = dot(Light, Normal);
	float Scale = 0.36f * NdotL;

	float Attention = Scale + 0.0769f; Attention *= Attention * 1.171f;	
	float Factor = 1.0f - saturate(abs(Scale) * 13.0f - 1.0f);

	float SSS = lerp(saturate(NdotL), Attention, Factor * Factor);
	return PushGamma(Radiance) * saturate(3.5f * SSS + 0.1f);
}

#endif

