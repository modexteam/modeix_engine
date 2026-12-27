#pragma once

namespace InventoryGridLayout
{
struct Extent { int x, y; };
struct Size { float width, height; };

constexpr Extent Footprint(Extent original, int columns, bool vertical, bool compact)
{
    Extent result = vertical ? Extent{original.y, original.x} : original;
    if (compact && columns > 0 && result.x > columns) result.x = columns;
    return result;
}

constexpr Size Fit(float availableWidth, float availableHeight, float aspect)
{
    if (aspect <= 0.f || availableWidth <= 0.f || availableHeight <= 0.f) return {};
    const float width = availableWidth < availableHeight * aspect ? availableWidth : availableHeight * aspect;
    return {width, width / aspect};
}
}
