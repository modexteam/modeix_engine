#pragma once

#include <cmath>

namespace ModeIX
{
// For an orthographic projection, translation is the clip coordinate of a
// stationary world origin. Quantize it on the shadow map's texel lattice.
inline float SnapSunClipTranslation(float clip, unsigned resolution)
{
    if (!resolution || !std::isfinite(clip))
        return clip;

    const double halfResolution = 0.5 * resolution;
    const double pixel = (static_cast<double>(clip) + 1.0) * halfResolution;
    return static_cast<float>(std::round(pixel) / halfResolution - 1.0);
}
}
