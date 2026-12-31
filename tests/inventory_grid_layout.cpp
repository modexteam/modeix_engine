#include "../src/xrGame/ui/InventoryGridLayout.h"

using namespace InventoryGridLayout;
static_assert(Footprint({6, 2}, false, true).x == 1);
static_assert(Footprint({6, 2}, false, true).y == 1);
static_assert(Footprint({6, 2}, false, false).x == 6);
static_assert(Footprint({2, 6}, true, true).x == 1);
static_assert(Footprint({1, 1}, false, true).x == 1);
static_assert(Footprint({6, 2}, true, false).x == 2);
static_assert(Footprint({6, 2}, true, false).y == 6);
static_assert(Fit(120, 100, 3).height == 40);
static_assert(Fit(120, 100, 1).width == 100);
static_assert(Fit(120, 100, 0).width == 0);
int main() {}

// A tall quick-slot icon fits without stretching or using a second cell.
static_assert(Fit(48, 48, .5f).width == 24);
static_assert(Fit(48, 48, .5f).height == 48);
