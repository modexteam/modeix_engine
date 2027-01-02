#include "../src/xrEngine/InteriorManager.h"
#include <cassert>

int main()
{
    using Manager = ModeIX::InteriorManager;
    // Rotated and nonuniform: local x maps to world y, local y to -world x.
    const Manager::Box box{{{{0.f, .25f, 0.f, -.5f}, {-.5f, 0.f, 0.f, 1.f},
                            {0.f, 0.f, .5f, 0.f}}}, {4.f, 2.f, 2.f}};
    Manager manager;
    assert(manager.update({2.f, 2.f, 0.f}) == Manager::Outside);
    manager.add({10, 0, box});
    assert(manager.update({2.98f, 2.f, 0.f}) == Manager::Outside);
    assert(manager.update({2.9f, 2.f, 0.f}) == 10);
    assert(manager.update({3.08f, 2.f, 0.f}) == 10);
    assert(manager.update({3.15f, 2.f, 0.f}) == Manager::Outside);
    manager.add({9, 0, box});
    assert(manager.update({2.f, 2.f, 0.f}) == 9);
    manager.add({8, 0, box});
    assert(manager.update({2.f, 2.f, 0.f}) == 9);
    manager.add({20, 1, box});
    assert(manager.update({2.f, 2.f, 0.f}) == 20);
    manager.remove(20);
    assert(manager.update({2.f, 2.f, 0.f}) == 8);
}
