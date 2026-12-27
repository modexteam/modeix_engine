#pragma once

namespace InventoryIconPolicy
{
constexpr unsigned TileSize = 128;
constexpr unsigned TileCount = 96;
constexpr unsigned JobsPerFrame = 2;
constexpr int MinAspect = 2;
constexpr int MaxAspect = 24;
constexpr float AspectScale = 8.f;

struct Axes { int across, up, depth; };

constexpr Axes Orient(float x, float y, float z, float aspect, int upOverride = -1)
{
    const float extent[] = {x, y, z};
    int axes[] = {0, 1, 2};
    for (int i = 1; i < 3; ++i)
        for (int j = i; j > 0 && extent[axes[j]] > extent[axes[j - 1]]; --j)
        {
            const int temp = axes[j]; axes[j] = axes[j - 1]; axes[j - 1] = temp;
        }
    if (upOverride >= 0 && upOverride < 3)
    {
        const int a = (upOverride + 1) % 3, b = (upOverride + 2) % 3;
        return extent[a] >= extent[b] ? Axes{a, upOverride, b} : Axes{b, upOverride, a};
    }
    const bool upright = axes[0] == 1 && y > 1.15f * extent[axes[1]] && aspect > .72f;
    return upright || aspect > 1.15f ? Axes{axes[1], axes[0], axes[2]} : Axes{axes[0], axes[1], axes[2]};
}

struct Frame { float width, height; };
constexpr Frame FitFrame(float width, float height, float aspect)
{
    // Preserve pixel proportions and limit the longest projected dimension to 88% of the tile.
    const float needed = height > width * aspect ? height : width * aspect;
    const float viewHeight = needed / .88f;
    return {viewHeight / aspect, viewHeight};
}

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
