#include "../src/xrGame/LedgeGrabPose.h"
#include <cassert>
#include <cmath>
#include <initializer_list>

int main()
{
    using LedgeGrabPose::Sample;
    for (const float time : {-1.f, 0.f, 1.f, 2.f})
    {
        const auto pose = Sample(time);
        assert(pose.forward == 0.f && pose.up == 0.f && pose.pitch == 0.f);
    }
    assert(Sample(0.24f).forward > 0.f && Sample(0.24f).up > 0.f);
    assert(Sample(0.80f).up < 0.f);
    for (int i = 1; i <= 1000; ++i)
    {
        const auto a = Sample((i - 1) / 1000.f);
        const auto b = Sample(i / 1000.f);
        assert(std::abs(a.forward - b.forward) < 0.002f);
        assert(std::abs(a.up - b.up) < 0.002f);
        assert(std::abs(a.pitch - b.pitch) < 0.003f);
    }
}
