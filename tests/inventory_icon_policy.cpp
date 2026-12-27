#include "../src/xrEngine/InventoryIconPolicy.h"

using namespace InventoryIconPolicy;
static_assert(!CanReuse(true, 123, 123));
static_assert(CanReuse(true, 122, 123));
static_assert(CanReuse(false, 123, 123));
static_assert(PreferCandidate(true, 0, false, 1, 100));
static_assert(!PreferCandidate(false, 1, true, 0, 100));
static_assert(PreferCandidate(false, 99, false, 100, 100));
static_assert(!PreferCandidate(false, 100, false, 99, 100));
static_assert(PreferCandidate(false, unsigned(-2), false, 0, 1));
static_assert(TileCount * TileSize * TileSize * 4 == 6 * 1024 * 1024);
int main() {}
