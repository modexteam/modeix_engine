#include "../src/xrEngine/R5FencePolicy.h"
#include <limits>

static_assert(R5::FenceReached(0, 0)); // unused frame allocator
static_assert(!R5::FenceReached(7, 8));
static_assert(R5::FenceReached(8, 8));
static_assert(R5::FenceReached(9, 8));
static_assert(!R5::FenceReached(std::numeric_limits<std::uint64_t>::max(), 8));
int main() {}
