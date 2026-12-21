#pragma once

namespace LedgeGrabPose
{
constexpr float duration = 0.70f;

struct Pose
{
    float forward, up, pitch;
};

inline Pose Sample(float progress)
{
    // Local HUD offsets (metres and radians): reach, pull, settle.
    constexpr float times[] = {0.f, 0.24f, 0.53f, 0.80f, 1.f};
    constexpr Pose poses[] = {
        {0.f, 0.f, 0.f}, {0.10f, 0.11f, -0.18f},
        {0.035f, -0.095f, 0.14f}, {-0.045f, -0.13f, 0.20f}, {0.f, 0.f, 0.f}
    };
    if (progress <= times[0]) return poses[0];
    if (progress >= times[4]) return poses[4];
    for (int i = 1; i < 5; ++i)
    {
        if (progress > times[i]) continue;
        float t = (progress - times[i - 1]) / (times[i] - times[i - 1]);
        t = t * t * (3.f - 2.f * t);
        const auto& a = poses[i - 1];
        const auto& b = poses[i];
        return {a.forward + t * (b.forward - a.forward), a.up + t * (b.up - a.up),
            a.pitch + t * (b.pitch - a.pitch)};
    }
    return poses[4];
}
}
