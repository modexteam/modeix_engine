#include <cassert>
#include <cmath>
#include <cstdint>

// Match a translation unit that has already included Windows headers.
#define min(a, b) (((a) < (b)) ? (a) : (b))
#include "../src/xrUI/Widgets/UIFade.h"
#undef min

static bool near(float a, float b) { return std::fabs(a - b) < 0.0001f; }

int main()
{
    UIFade fade;
    assert(fade.Alpha(0) == 1.f);
    fade.Start(100, 0.f, 1.f, 100.f);
    assert(fade.Alpha(100) == 0.f);
    assert(near(fade.Alpha(130), .3f));
    assert(fade.Alpha(300) == 1.f);
    fade.Start(130, fade.Alpha(130), 0.f, 100.f);
    assert(near(fade.Alpha(130), .3f));
    assert(near(fade.Alpha(150), .1f));
    fade.Start(150, fade.Alpha(150), 1.f, 100.f);
    assert(near(fade.Alpha(150), .1f));
    assert(near(fade.Alpha(170), .3f));
    assert(fade.Alpha(250) == 1.f);
    fade.Start(260, 0.f, 1.f, 0.f);
    assert(fade.Alpha(260) == 1.f);
}
