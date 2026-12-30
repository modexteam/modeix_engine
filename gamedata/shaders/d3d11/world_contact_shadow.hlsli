#ifndef MODEIX_WORLD_CONTACT_SHADOW
#define MODEIX_WORLD_CONTACT_SHADOW

// Short view-space ray, not a replacement for the cascaded shadow map.
float modeix_world_contact(float3 position, float3 normal, float3 toLight,
                           float rayLength, float maxDepth)
{
    const float fade = 1.0f - smoothstep(maxDepth * 0.75f, maxDepth, position.z);
    if (fade <= 0.0f || dot(normal, toLight) <= 0.0f)
        return 0.0f;

    const float3 origin = position + normal * 0.025f;
    float occlusion = 0.0f;
    [loop]
    for (int i = 1; i <= 8; ++i)
    {
        const float t = float(i) / 8.0f;
        const float3 samplePoint = origin + toLight * (rayLength * t);
        const float4 clipPoint = mul(m_P, float4(samplePoint, 1.0f));
        if (clipPoint.w <= 0.0f)
            break;
        const float2 uv = clipPoint.xy / clipPoint.w * float2(0.5f, -0.5f) + 0.5f;
        if (any(uv <= 0.0f) || any(uv >= 1.0f))
            break;
        const float depth = s_position.SampleLevel(smp_nofilter, uv, 0.0f).x;
        if (depth < 0.02f || depth >= 1.0f)
            continue;
        const float sceneZ = depth_unpack.x / (depth - depth_unpack.y);
        const float gap = samplePoint.z - sceneZ;
        const float thickness = max(0.045f, rayLength * 0.15f);
        const float hit = smoothstep(0.008f, 0.025f, gap) *
                          (1.0f - smoothstep(thickness * 0.5f, thickness, gap));
        const float2 edge = min(uv, 1.0f - uv);
        occlusion = max(occlusion, hit * smoothstep(0.0f, 0.025f, min(edge.x, edge.y)) * (1.0f - t * 0.5f));
    }
    return occlusion * fade;
}

#endif
