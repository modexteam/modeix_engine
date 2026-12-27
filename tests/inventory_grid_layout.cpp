#include "../src/xrGame/ui/InventoryGridLayout.h"

using namespace InventoryGridLayout;
static_assert(Footprint({6, 2}, 4, false, true).x == 4);
static_assert(Footprint({6, 2}, 4, false, true).y == 2);
static_assert(Footprint({6, 2}, 7, false, false).x == 6);
static_assert(Footprint({2, 6}, 4, true, true).x == 4);
static_assert(Footprint({1, 1}, 4, false, true).x == 1);
static_assert(Footprint({6, 2}, 0, false, true).x == 6);
static_assert(Fit(120, 100, 3).height == 40);
static_assert(Fit(120, 100, 1).width == 100);
static_assert(Fit(120, 100, 0).width == 0);
int main() {}
