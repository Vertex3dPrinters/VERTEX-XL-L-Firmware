#pragma once
#include <stdint.h>

namespace xl_sensor {
enum class Source : uint8_t { hotend, bed };
enum class Result : uint8_t { persistent, intermittent, related_x, related_y, multiple, not_reproduced, skipped, low_temperature };

struct Health {
    float previous = 0;
    float drop_reference = 0;
    uint16_t raw = 0;
    uint16_t events = 0;
    uint8_t bad_run = 0;
    bool initialized = false;
    bool was_healthy = false;
    bool bad = false;
    bool abrupt = false;
    bool rail = false;
    bool drop_pending = false;

    constexpr bool sample(uint16_t next_raw, float temperature, Source source) {
        rail = next_raw <= 3*16 || next_raw >= 1020*16;
        const bool finite = temperature == temperature && temperature > -100 && temperature < 1000;
        const float reference = source == Source::bed && drop_pending ? drop_reference : previous;
        const bool dropping = initialized && reference >= 15 && finite && reference-temperature >= (source == Source::bed ? 8.f : 25.f);
        // Confirm a bed drop twice; a single ADC spike is not a sustained temperature drop.
        abrupt = dropping && (source != Source::bed || drop_pending);
        drop_pending = source == Source::bed && dropping;
        if (drop_pending) drop_reference = reference;
        const bool invalid = rail || !finite || temperature < 10 || temperature > 350 || abrupt;
        if (invalid && !bad && events != UINT16_MAX) ++events;
        bad = invalid;
        if (invalid) { if (bad_run != UINT8_MAX) ++bad_run; }
        else { bad_run = 0; was_healthy = true; }
        raw = next_raw;
        previous = temperature;
        initialized = true;
        return rail || abrupt || !finite;
    }
};

constexpr Result classify(bool safe, bool persistent, uint8_t x_events, uint8_t y_events, bool other_sensor_bad) {
    return other_sensor_bad ? Result::multiple : persistent ? Result::persistent : !safe ? Result::skipped
        : x_events && !y_events ? Result::related_x
        : y_events && !x_events ? Result::related_y
        : x_events || y_events ? Result::intermittent : Result::not_reproduced;
}

constexpr float sweep_target(uint8_t leg, float origin, float lower, float upper) {
    return leg == 0 ? lower+2.f : leg == 1 ? upper-2.f : origin;
}
}
