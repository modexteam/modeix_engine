#pragma once

#include <cmath>

namespace ParkourSettings
{
inline float Number(LPCSTR key, float fallback, float lo, float hi)
{
    float value = READ_IF_EXISTS(pSettings, r_float, "parkour", key, fallback);
    return std::isfinite(value) ? _min(_max(value, lo), hi) : fallback;
}
inline float Duration() { return Number("duration", 0.70f, 0.25f, 3.f); }
inline LPCSTR Text(LPCSTR key, LPCSTR fallback)
{
    const auto text = READ_IF_EXISTS(pSettings, r_string, "parkour", key, fallback);
    return text ? text : fallback;
}
}
