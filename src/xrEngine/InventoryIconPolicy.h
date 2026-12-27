#pragma once

namespace InventoryIconPolicy
{
constexpr unsigned TileSize = 128;
constexpr unsigned TileCount = 96;
constexpr unsigned JobsPerFrame = 2;
constexpr int MinAspect = 2;
constexpr int MaxAspect = 24;
constexpr float AspectScale = 8.f;

constexpr bool CanReuse(bool ready, unsigned lastUse, unsigned frame)
{
    return !ready || lastUse != frame;
}

constexpr bool PreferCandidate(bool empty, unsigned lastUse, bool bestEmpty,
    unsigned bestLastUse, unsigned frame)
{
    if (empty != bestEmpty)
        return empty;
    return !empty && frame - lastUse > frame - bestLastUse;
}
}
