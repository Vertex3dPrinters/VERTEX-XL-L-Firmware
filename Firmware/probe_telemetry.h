#pragma once
#include <stdint.h>

struct XlProbeTelemetry {
    uint32_t last = 0;
    uint8_t previous = 2;
    bool update(bool detected, uint32_t now) {
        const uint32_t elapsed = now-last;
        if (elapsed < 20 || (previous == detected && elapsed < 1000)) return false;
        last = now;
        previous = detected;
        return true;
    }
};
