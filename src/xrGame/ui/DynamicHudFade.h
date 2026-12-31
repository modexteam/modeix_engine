#pragma once
#include <algorithm>

// Independent state per widget group. Hold time and fades are in seconds.
struct DynamicHudFade
{
    float opacity = 0.f;
    float remaining = 0.f;

    float Update(bool reveal, float dt, float hold, float fadeIn, float fadeOut)
    {
        if (reveal) remaining = (std::max)(hold, 0.f);
        const bool visible = reveal || remaining > dt;
        if (!reveal) remaining = (std::max)(0.f, remaining - dt);
        const float duration = visible ? fadeIn : fadeOut;
        opacity = duration > 0.f ? std::clamp(opacity + (visible ? dt : -dt) / duration, 0.f, 1.f) : float(visible);
        return opacity;
    }
};

constexpr bool DynamicHudShouldReveal(bool alive, bool nearbyEnemy, bool hit, bool quickUse)
{
    return alive && (nearbyEnemy || hit || quickUse);
}

constexpr bool DynamicHudThreatCandidate(bool alive, bool hostile, float distanceSquared, float radiusSquared)
{
    return alive && hostile && distanceSquared <= radiusSquared;
}

constexpr bool DynamicHudIsQuickUse(int command, int first, int last)
{
    return command >= first && command <= last;
}

constexpr float DynamicHudDisplayOpacity(float gameplayOpacity, bool inventory)
{
    return inventory ? 1.f : gameplayOpacity;
}
