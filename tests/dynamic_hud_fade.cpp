#include "../src/xrGame/ui/DynamicHudFade.h"
#include <cassert>

int main()
{
    // Candidates come from a box query around the actor; direction is not a predicate.
    assert(DynamicHudThreatCandidate(true, true, 16.f, 625.f)); // side or front
    assert(!DynamicHudThreatCandidate(true, false, 16.f, 625.f)); // friendly / neutral
    assert(!DynamicHudThreatCandidate(false, true, 16.f, 625.f)); // dead
    assert(!DynamicHudThreatCandidate(true, true, 626.f, 625.f)); // outside sphere
    assert(!DynamicHudShouldReveal(true, false, false, false));
    assert(DynamicHudShouldReveal(true, true, false, false));
    assert(DynamicHudShouldReveal(true, false, true, false));
    for (int slot = 1; slot <= 4; ++slot)
        assert(DynamicHudShouldReveal(true, false, false, DynamicHudIsQuickUse(slot, 1, 4)));
    assert(!DynamicHudShouldReveal(false, true, true, true));
    assert(!DynamicHudIsQuickUse(0, 1, 4) && !DynamicHudIsQuickUse(5, 1, 4));
    assert(DynamicHudDisplayOpacity(0.f, true) == 1.f);
    assert(DynamicHudDisplayOpacity(.25f, false) == .25f);
    DynamicHudFade fade;
    assert(fade.Update(false, .125f, 1.f, .25f, .5f) == 0.f);
    assert(fade.Update(true, .125f, 1.f, .25f, .5f) == .5f);
    assert(fade.Update(false, .125f, 1.f, .25f, .5f) == 1.f);
    assert(fade.Update(false, .75f, 1.f, .25f, .5f) == 1.f);
    assert(fade.Update(true, .125f, 1.f, .25f, .5f) == 1.f);
    assert(fade.Update(false, .875f, 1.f, .25f, .5f) == 1.f);
    assert(fade.Update(false, .125f, 1.f, .25f, .5f) == .75f);
    assert(fade.Update(false, .375f, 1.f, .25f, .5f) == 0.f);
    assert(fade.Update(true, .01f, 0.f, 0.f, 0.f) == 1.f);
    assert(fade.Update(false, .01f, 0.f, 0.f, 0.f) == 0.f);
}
