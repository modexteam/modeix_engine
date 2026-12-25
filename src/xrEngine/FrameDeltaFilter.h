#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

class FrameDeltaFilter
{
    static constexpr std::size_t Capacity = 8;
    std::array<float, Capacity> samples{};
    std::size_t next = 0;
    std::size_t count = 0;

public:
    void Reset() { next = count = 0; }

    float Push(float delta)
    {
        samples[next] = delta;
        next = (next + 1) % Capacity;
        if (count < Capacity)
            ++count;

        auto scratch = samples;
        std::sort(scratch.begin(), scratch.begin() + count);
        const auto mid = count / 2;
        const float median = count % 2 ? scratch[mid] : (scratch[mid - 1] + scratch[mid]) * 0.5f;
        float cutoff = median * 2.f;
        if (count >= 5)
        {
            for (std::size_t i = 0; i < count; ++i)
                scratch[i] = std::abs(samples[i] - median);
            std::nth_element(scratch.begin(), scratch.begin() + mid, scratch.begin() + count);
            cutoff = median + 3.f * scratch[mid];
        }

        float sum = 0.f;
        std::size_t accepted = 0;
        for (std::size_t i = 0; i < count; ++i)
        {
            if (samples[i] <= cutoff)
            {
                sum += samples[i];
                ++accepted;
            }
        }
        return accepted ? sum / accepted : median;
    }
};
