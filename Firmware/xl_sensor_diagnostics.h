#pragma once
#ifdef VERTEX_XL
#include <stdint.h>

uint8_t xl_sensor_sample(uint16_t hotend_raw, float hotend_c, uint16_t bed_raw, float bed_c);
void xl_sensor_fault(uint8_t source, bool high_temperature);
void xl_sensor_service();
bool xl_sensor_pending();
bool xl_sensor_owns_alert();
void xl_sensor_run();
void xl_sensor_show_result();
bool xl_sensor_selftest(uint8_t source);
#endif
