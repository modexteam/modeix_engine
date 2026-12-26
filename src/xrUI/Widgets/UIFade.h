#pragma once

#include <cstdint>

// Adapted from the reversible linear fade in OGSR-Engine 3.612_SoC,
// ogsr_engine/xrGame/ui/UIWindow.cpp (GSC Game World / OGSR contributors).
class UIFade
{
    std::uint64_t start = 0;
    float from = 1.f;
    float target = 1.f;
    float duration = 0.f;
public:
    float Alpha(std::uint64_t now) const
    {
        if (duration <= 0.f) return target;
        const float elapsed = float(now - start);
        const float t = elapsed >= duration ? 1.f : elapsed / duration;
        return from + (target - from) * t;
    }

    void Start(std::uint64_t now, float initial, float end, float fullDuration)
    {
        start = now;
        from = initial;
        target = end;
        duration = fullDuration * (initial > end ? initial - end : end - initial);
    }
};
