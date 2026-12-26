#include "../src/Layers/xrRender/CrowdLodPolicy.h"
#include <cassert>
#include <limits>

struct Window { unsigned num_tris; };

int main()
{
    using namespace CrowdLod;
    assert(Tier(0, 3000000, 1600.f, 1.f, 1.f) == 0);
    assert(Tier(2, 149999, 1600.f, 1.f, 1.f) == 0);
    assert(Tier(2, 3000000, 16.f, 1.f, 1.f) == 0);
    assert(Tier(1, 1000000, 49.f, 1.f, 1.f) == 1);
    assert(Tier(1, 2000000, 196.f, 1.f, 1.f) == 2);
    assert(Tier(1, 3000000, 1600.f, 1.f, 1.f) == 3);
    assert(Tier(1, 3000000, 196.f, 1.f, 2.f) == 1); // zoom protects detail
    assert(Tier(2, 3000000, 100.f, 1.f, 1.f) == 2);
    assert(Tier(1, 3000000, std::numeric_limits<float>::quiet_NaN(), 1.f, 1.f) == 0);
    assert(!UseProxy(1, 3000000, 40000));
    assert(!UseProxy(3, 3000000, 0));
    assert(!UseProxy(3, 3000000, 400000));
    assert(UseProxy(2, 3000000, 40000));
    const Window windows[] = {{64000}, {0}, {29000}, {30000}, {9000}};
    assert(SelectWindow(windows, 5, 0) == 0);
    assert(SelectWindow(windows, 5, 1) == 2);
    assert(SelectWindow(windows, 5, 2) == 4);
    assert(SelectWindow(windows, 5, 3) == 4);
    assert(SelectWindow<Window>(nullptr, 0, 1) == 0);
    assert(SelectWindow(windows, 1, 3) == 0);
}
