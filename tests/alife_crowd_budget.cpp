#include <cstdint>

// Windows SDK compatibility macros expand these names even in declarations.
#define near
#define far
#include "../src/xrGame/ALifeCrowdBudget.h"
#undef near
#undef far
#include <cassert>

int main()
{
    ALifeCrowd::Budget budget;
    budget.Begin(7);
    assert(budget.Promote(4, 8, 4, false, false));
    assert(!budget.Promote(1, 8, 4, false, false));
    assert(budget.Promote(4, 8, 4, true, true));
    assert(!budget.Promote(1, 8, 4, true, false));
    assert(budget.Demote(12, 12));
    budget.Begin(7);
    assert(!budget.Demote(1, 12));
    assert(!budget.Promote(1, 8, 4, true, false));

    budget.Begin(8);
    assert(budget.Promote(30, 8, 4, false, false));
    assert(!budget.Promote(30, 8, 4, false, false));
    assert(budget.Promote(4, 8, 4, true, false));
    assert(budget.Demote(30, 12));
    assert(!budget.Demote(1, 12));

    budget.Begin(UINT32_MAX);
    assert(budget.Promote(1, 8, 4, false, true)); // progress even after a slow scan
    assert(!budget.Promote(1, 8, 4, false, true));
    assert(budget.Promote(1, 8, 4, true, true));
    budget.Begin(0);
    assert(budget.used == 0 && budget.demoted == 0);
    assert(!budget.Promote(0, 8, 4, true, false));
    assert(!budget.Promote(1, 0, 0, false, false));
    assert(ALifeCrowd::LimitedDistance(135.f, 65.f) == 65.f);
    assert(ALifeCrowd::LimitedDistance(40.f, 65.f) == 40.f);
    assert(ALifeCrowd::LimitedDistance(40.f, 0.f) == 40.f);
}
