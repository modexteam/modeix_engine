#include "../src/Layers/xrRender/SunCascadeSnap.h"
#include <cassert>
#include <initializer_list>

int main()
{
    using ModeIX::SnapSunClipTranslation;
    assert(SnapSunClipTranslation(0.25f, 0) == 0.25f);
    for (unsigned size : {512u, 2048u, 4095u})
    {
        const double half = size * 0.5;
        for (int pixel = -3; pixel <= 3; ++pixel)
        {
            const float a = static_cast<float>((pixel - 0.24) / half - 1.0);
            const float b = static_cast<float>((pixel + 0.24) / half - 1.0);
            const float snapped = SnapSunClipTranslation(a, size);
            assert(snapped == SnapSunClipTranslation(b, size));
            assert(std::abs((snapped + 1.0) * half - pixel) < 0.001);
            assert(std::abs(snapped - a) <= 1.0 / size);
        }
    }
}
