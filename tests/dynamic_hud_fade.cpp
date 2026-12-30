#include "../src/xrGame/ui/DynamicHudFade.h"
#include <cassert>

int main()
{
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
