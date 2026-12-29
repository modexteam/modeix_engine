#ifndef MODEIX_NEUTRAL_FILMIC_HLSLI
#define MODEIX_NEUTRAL_FILMIC_HLSLI

// Compress the brightest channel rather than applying three separate curves.
// Lift no blacks, keep the neutral axis, and gradually desaturate highlights.
float3 modeix_neutral_filmic(float3 rgb)
{
    const float knee = 0.76f;
    const float headroom = 1.0f - knee;
    rgb = max(rgb, 0.0f);
    const float peak = max(rgb.r, max(rgb.g, rgb.b));
    if (peak <= knee)
        return rgb;

    const float shoulder = 1.0f - headroom * (headroom / (peak - knee + headroom));
    rgb *= shoulder / peak;
    const float desaturation = 1.0f - rcp(1.0f + 0.15f * (peak - shoulder));
    return lerp(rgb, shoulder.xxx, desaturation);
}

#endif
