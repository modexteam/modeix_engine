#pragma once

#include <cstdint>

namespace CrowdLod
{
// Approximate projected diameter as a fraction of viewport height. Squared to
// avoid a square root in the render graph. Keep close and invalid bounds intact.
inline unsigned Tier(int mode, std::uint64_t triangles, float distanceSq,
    float radius, float projectionY)
{
    if (mode <= 0 || triangles < 150000 || !(radius > 0.f) ||
        !(projectionY > 0.f) || !(distanceSq > 16.f))
        return 0;
    const float projectedSq = radius * radius * projectionY * projectionY / distanceSq;
    const float scale = mode >= 2 ? 1.5f : 1.f;
    const auto below = [projectedSq, scale](float threshold)
    {
        const float limit = threshold * scale;
        return projectedSq < limit * limit;
    };
    if (below(.045f)) return 3;
    if (below(.09f)) return 2;
    if (below(.17f)) return 1;
    return 0;
}

// Return the first authored window within budget, or the cheapest nonempty
// window. Do not assume the exporter ordered its windows by triangle count.
template<class Window>
inline std::uint32_t SelectWindow(const Window* windows, std::uint32_t count, unsigned tier)
{
    if (!windows || !count || tier == 0 || tier > 3) return 0;
    const auto target = windows[0].num_tris >> tier;
    std::uint32_t cheapest = 0;
    for (std::uint32_t i = 0; i < count; ++i)
    {
        const auto triangles = windows[i].num_tris;
        if (!triangles) continue;
        if (!windows[cheapest].num_tris || triangles < windows[cheapest].num_tris) cheapest = i;
        if (triangles <= target) return i;
    }
    return cheapest;
}

inline bool UseProxy(unsigned tier, std::uint64_t full, std::uint64_t proxy)
{
    return tier >= 2 && proxy > 0 && proxy <= full / 8;
}
}
