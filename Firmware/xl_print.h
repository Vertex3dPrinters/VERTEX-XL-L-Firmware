#pragma once
#include <stdint.h>

inline bool xl_status_filename_phase(uint32_t elapsed_ms) { return (elapsed_ms / 10000UL) & 1; }
inline uint8_t xl_progress_character(uint8_t columns) { return columns ? 0xc9 + (columns < 5 ? columns : 5) : ' '; }

#ifdef VERTEX_XL
extern uint16_t xl_soak_remaining;
void xl_reset_status_cycle();
void xl_soak_reset();
bool xl_prepare_bed(uint16_t soak_seconds);
void xl_park_finished();

class XlProbeTemperature {
    bool outer;
public:
    XlProbeTemperature();
    ~XlProbeTemperature();
    bool ready() const;
};
#endif
