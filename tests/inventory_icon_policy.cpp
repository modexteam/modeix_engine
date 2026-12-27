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
// Front faces are broad, and the long dimension follows the available destination.
static_assert(Orient(0.08f, 0.2f, 1.0f, .4f).across == 2);
static_assert(Orient(0.08f, 0.2f, 1.0f, .4f).depth == 0);
static_assert(Orient(0.6f, 1.0f, 0.2f, 1.f).up == 1);
static_assert(Orient(1.f, 0.1f, 0.6f, 1.4f).up == 0);
static_assert(Orient(1.f, 0.1f, 0.6f, .8f, 2).up == 2);
constexpr auto wide = FitFrame(2.f, .25f, .5f);
static_assert(wide.width > 2.f && wide.height > 1.f && wide.width / wide.height == 2.f);
constexpr auto tall = FitFrame(.4f, 3.f, 2.f);
static_assert(tall.height > 3.f && tall.width > 1.5f && tall.height / tall.width == 2.f);
int main() {}
