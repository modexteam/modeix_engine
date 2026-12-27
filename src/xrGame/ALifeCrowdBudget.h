#pragma once

#include <cstdint>

namespace ALifeCrowd
{
// Budgets are per rendered frame, not per ALife scheduler invocation.
struct Budget
{
    unsigned used = 0;
    unsigned demoted = 0;
    std::uint32_t frame = 0;
    bool initialized = false;

    void Begin(std::uint32_t nextFrame)
    {
        if (initialized && frame == nextFrame) return;
        initialized = true;
        frame = nextFrame;
        used = demoted = 0;
    }

    bool Promote(unsigned cost, unsigned limit, unsigned reserve, bool withinPriorityRadius, bool timeExpired)
    {
        if (!cost || !limit) return false;
        if (!withinPriorityRadius && timeExpired && used) return false;
        const auto ceiling = withinPriorityRadius ? limit : limit - (reserve < limit ? reserve : limit - 1);
        // A group stays atomic. Even an oversized group must be able to make
        // progress, but it monopolizes the available budget for this frame.
        const auto charge = cost < ceiling ? cost : ceiling;
        if (used >= ceiling || charge > ceiling - used) return false;
        used += charge;
        return true;
    }

    bool Demote(unsigned cost, unsigned limit)
    {
        if (!cost || !limit || demoted >= limit) return false;
        const auto charge = cost < limit ? cost : limit;
        if (charge > limit - demoted) return false;
        demoted += charge;
        return true;
    }
};

inline float LimitedDistance(float original, float cap)
{
    return cap > 0.f && cap < original ? cap : original;
}
}
