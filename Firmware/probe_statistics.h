#pragma once
#include <stdint.h>

// Reject isolated readings without smoothing genuine changes in bed shape.
struct ProbeSamples {
    float values[10] = {};
    uint8_t count = 0;
    constexpr void add(float z) {
        uint8_t i = count++;
        while (i && values[i-1] > z) {
            values[i] = values[i-1];
            --i;
        }
        values[i] = z;
    }
    constexpr float span() const { return count ? values[count-1]-values[0] : 0.f; }
    constexpr float estimate() const {
        const uint8_t trim = count >= 3 ? 1 : 0;
        float total = 0.f;
        for (uint8_t i = trim; i < count-trim; ++i) total += values[i];
        return total / (count-2*trim);
    }
};
