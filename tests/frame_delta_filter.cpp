#include "../src/xrEngine/FrameDeltaFilter.h"
#include <cassert>
#include <cmath>

int main()
{
    FrameDeltaFilter filter;
    for (int i = 0; i < 8; ++i)
        assert(filter.Push(1.f) == 1.f);
    assert(filter.Push(100.f) == 1.f);
    for (int i = 0; i < 8; ++i)
        filter.Push(2.f);
    assert(filter.Push(2.f) == 2.f);

    // After chronological eviction only the eighth old value (1) and seven
    // newer values (2) remain. Sorting the ring itself retains stale samples.
    filter.Reset();
    for (int i = 0; i < 7; ++i)
        filter.Push(3.f);
    filter.Push(1.f);
    float result = 0.f;
    for (int i = 0; i < 7; ++i)
        result = filter.Push(2.f);
    assert(std::abs(result - 15.f / 8.f) < 0.00001f);
    filter.Reset();
    assert(filter.Push(4.f) == 4.f);
}
