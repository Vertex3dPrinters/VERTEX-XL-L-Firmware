#include "Configuration.h"
#ifdef VERTEX_XL
#include "xl_sensor_diagnostics.h"
#include "thermistor_health.h"
#include "Marlin.h"
#include "ConfigurationStore.h"
#include "mesh_bed_calibration.h"
#include "planner.h"
#include "stepper.h"
#include "temperature.h"
#include "ultralcd.h"
#include "tmc2130.h"
#include "mesh_bed_leveling.h"
#include "mmu2.h"
#include "messages.h"
#include "language.h"
#include <util/atomic.h>

namespace {
enum class Phase : uint8_t { idle, pending, running, finished };
volatile Phase phase = Phase::idle;
volatile bool unsafe_temperature = false;
volatile bool unsafe_position = false;
volatile uint8_t affected = 0;
volatile uint8_t fault_sources = 0;
volatile bool initial_abrupt = false;
volatile bool selftest = false;
volatile bool repeated_fault = false;
volatile bool motion_active = false;
volatile int8_t motion_axis = -1, fault_axis = -1;
xl_sensor::Health health[2];
struct Reading { uint16_t raw[2]; int16_t decic[2]; };
Reading history[8];
uint8_t history_head = 0;
uint32_t samples = 0;
xl_sensor::Result result = xl_sensor::Result::skipped;
uint8_t axis_events[2] = {};
uint32_t started;

int16_t decic(float value) {
    return value == value && value > -100 && value < 1000 ? int16_t(value*10) : INT16_MIN;
}

xl_sensor::Health snapshot(uint8_t sensor) {
    xl_sensor::Health value;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { value = health[sensor]; }
    return value;
}

bool heaters_off() {
    return !target_temperature[0] && !target_temperature_bed && !READ(HEATER_0_PIN) && !READ(HEATER_BED_PIN);
}

bool can_continue() {
    return heaters_off() && !unsafe_temperature && !unsafe_position && !repeated_fault && !planner_aborted && !tmc2130_sg_crash
        && !MMU2::mmu2.GetCommandInProgress()
        && (!selftest || !get_temp_error())
        && axis_known_position[0] && axis_known_position[1] && axis_known_position[2]
        && uint32_t(_millis()-started) <= 45000UL;
}

void report_sample() {
    const xl_sensor::Health hot = snapshot(0), bed = snapshot(1);
    printf_P(PSTR("XL_SENSOR stage=sample ms=%lu x_steps=%ld y_steps=%ld z_steps=%ld hotend_raw=%u bed_raw=%u hotend_dc=%d bed_dc=%d\n"),
        uint32_t(_millis()-started),st_get_position(0),st_get_position(1),st_get_position(2),
        hot.raw,bed.raw,decic(hot.previous),decic(bed.previous));
}

bool observe(uint16_t milliseconds = 540) {
    delay_keep_alive(milliseconds);
    report_sample();
    return can_continue();
}

void report_history() {
    Reading saved[8];
    uint8_t head;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { memcpy(saved,history,sizeof(saved)); head = history_head; }
    for (uint8_t i = 0; i < 8; ++i) {
        const Reading& r = saved[(head+i)%8];
        printf_P(PSTR("XL_SENSOR stage=history hotend_raw=%u bed_raw=%u hotend_dc=%d bed_dc=%d\n"),
            r.raw[0],r.raw[1],r.decic[0],r.decic[1]);
    }
}

bool move_physical(float x, float y, float z, float speed) {
    if (!can_continue() || x < min_pos[0] || x > max_pos[0] || y < min_pos[1] || y > max_pos[1]
        || z < min_pos[2] || z > max_pos[2]) return false;
    machine2world(x,y,current_position[0],current_position[1]);
    current_position[2] = z;
    motion_active = true;
    plan_buffer_line_curposXYZE(speed);
    st_synchronize();
    motion_active = false;
    return can_continue();
}

void progress(char axis, uint8_t step) {
    lcd_setalertstatuspgm(_T(axis == 'X' ? MSG_XL_THERM_CHECK_X : MSG_XL_THERM_CHECK_Y),LCD_STATUS_CRITICAL);
    printf_P(PSTR("XL_SENSOR stage=motion axis=%c step=%u total=3 heaters=off\n"),axis,step);
}
}

uint8_t xl_sensor_sample(uint16_t hotend_raw, float hotend_c, uint16_t bed_raw, float bed_c) {
    uint8_t flags = health[0].sample(hotend_raw,hotend_c,xl_sensor::Source::hotend) ? 1 : 0;
    if (health[1].sample(bed_raw,bed_c,xl_sensor::Source::bed)) flags |= 2;
    history[history_head] = {{hotend_raw,bed_raw},{decic(hotend_c),decic(bed_c)}};
    history_head = (history_head+1) % 8;
    ++samples;
    return flags;
}

void xl_sensor_fault(uint8_t source, bool high_temperature) {
    if (homing_flag || tmc2130_sg_crash) unsafe_position = true;
    if (high_temperature) unsafe_temperature = true;
    if (source > 1) return;
    fault_sources |= 1 << source;
    if (phase == Phase::running) {
        repeated_fault = true;
        if (fault_axis < 0) fault_axis = motion_axis;
    }
    if (selftest && phase == Phase::running) {
        affected = source;
        initial_abrupt = health[source].abrupt;
    }
    if (phase != Phase::idle) return;
    affected = source;
    initial_abrupt = health[source].abrupt;
    phase = Phase::pending;
}

void xl_sensor_service() {
    // Run in the main context: stop a sweep at the next complete ADC acquisition.
    if (phase == Phase::running && motion_active && (repeated_fault || unsafe_temperature) && !planner_aborted)
        planner_abort_hard();
}

bool xl_sensor_pending() { return phase == Phase::pending; }
bool xl_sensor_owns_alert() { return phase == Phase::running || phase == Phase::finished; }

void xl_sensor_show_result() {
    if (unsafe_temperature) {
        lcd_setalertstatuspgm(_T(MSG_XL_THERM_MAXTEMP),LCD_STATUS_CRITICAL);
        return;
    }
    const char* message = MSG_XL_THERM_SKIPPED;
    switch (result) {
    case xl_sensor::Result::persistent: message = affected ? MSG_XL_THERM_BED_FAULT : MSG_XL_THERM_HOTEND_FAULT; break;
    case xl_sensor::Result::intermittent: message = MSG_XL_THERM_UNSTABLE; break;
    case xl_sensor::Result::related_x: message = MSG_XL_THERM_X_FAULT; break;
    case xl_sensor::Result::related_y: message = MSG_XL_THERM_Y_FAULT; break;
    case xl_sensor::Result::multiple: message = MSG_XL_THERM_ADC_FAULT; break;
    case xl_sensor::Result::not_reproduced: message = MSG_XL_THERM_NOT_REPRODUCED; break;
    case xl_sensor::Result::low_temperature: message = MSG_XL_THERM_LOW_TEMP; break;
    default: break;
    }
    lcd_setalertstatuspgm(_T(message),LCD_STATUS_CRITICAL);
}

void xl_sensor_run() {
    if (!xl_sensor_pending()) return;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        repeated_fault = false;
        motion_axis = fault_axis = -1;
        phase = Phase::running;
    }
    started = _millis();
    disable_heater();
    uint32_t count;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { count = samples; }
    printf_P(PSTR("XL_SENSOR stage=begin source=%u mode=%S samples=%lu x_steps=%ld y_steps=%ld z_steps=%ld heaters=off\n"),
        affected,selftest ? PSTR("selftest") : PSTR("fault"),count,st_get_position(0),st_get_position(1),st_get_position(2));
    report_history();
    lcd_setalertstatuspgm(_T(MSG_XL_THERM_PREPARE),LCD_STATUS_CRITICAL);
    // A recovered reading never clears the native thermal latch.
    bool safe = (selftest || (IsStopped() && get_temp_error())) && !homing_flag && can_continue();
    const char* reason = safe ? PSTR("none") : PSTR("unsafe_or_unreferenced");
    const xl_sensor::Health initial = snapshot(affected);
    bool persistent = false;
    bool other_bad = false;
    bool motion_started = false;
    if (!observe(540)) { safe = false; reason = PSTR("unsafe_or_unreferenced"); }
    if (!unsafe_temperature) WRITE(BEEPER, LOW);
    const xl_sensor::Health resting = snapshot(affected);
    if (resting.bad_run >= 3 && (resting.rail || initial_abrupt)) persistent = true;
    other_bad = (fault_sources & (1 << (1-affected))) || snapshot(1-affected).bad;
    if ((!initial.was_healthy || resting.bad_run >= 3) && !resting.rail && !initial_abrupt) {
        result = xl_sensor::Result::low_temperature;
        safe = false;
        reason = PSTR("low_temperature_or_sensor");
    } else if (persistent) {
        result = xl_sensor::classify(safe,true,0,0,other_bad);
        safe = false;
        reason = PSTR("persistent_signal");
    } else if (safe) {
        const float origin[3] = {st_get_position_mm(0),st_get_position_mm(1),st_get_position_mm(2)};
        const float raised_z = max(10.f,origin[2]+5.f);
        if (origin[0] < min_pos[0] || origin[0] > max_pos[0]
            || origin[1] < min_pos[1] || origin[1] > max_pos[1] || raised_z > max_pos[2]
            || max_pos[0]-min_pos[0] <= 4 || max_pos[1]-min_pos[1] <= 4) {
            safe = false; reason = PSTR("insufficient_margin");
        }
        if (safe) {
            motion_started = true;
            SERIAL_ECHOLNPGM("XL_SENSOR stage=lift referenced=1 heaters=off");
            if (!move_physical(origin[0],origin[1],raised_z,16.f)) safe = false;
        }
        for (uint8_t order = 0; order < 2 && safe; ++order) {
            const uint8_t axis = order ? 1-affected : affected; // bed -> Y first; hotend -> X first
            motion_axis = axis;
            for (uint8_t leg = 0; leg < 3 && safe; ++leg) {
                progress(axis ? 'Y' : 'X',leg+1);
                float xy[2] = {origin[0],origin[1]};
                xy[axis] = xl_sensor::sweep_target(leg,origin[axis],min_pos[axis],max_pos[axis]);
                safe = move_physical(xy[0],xy[1],raised_z,60.f) && observe(270);
            }
            motion_axis = -1;
        }
        if (repeated_fault && fault_axis >= 0) axis_events[fault_axis] = 1;
        other_bad = other_bad || snapshot(1-affected).bad;
        result = xl_sensor::classify(safe || repeated_fault,false,axis_events[0],axis_events[1],other_bad);
        if (repeated_fault && !unsafe_temperature) {
            if (fault_axis < 0) result = xl_sensor::Result::intermittent;
            reason = PSTR("fault_during_sweep");
        } else if (!safe && motion_started) reason = PSTR("motion_aborted_or_timeout");
    }
    if (repeated_fault && !persistent && !unsafe_temperature && !motion_started) {
        result = other_bad ? xl_sensor::Result::multiple : xl_sensor::Result::intermittent;
        reason = PSTR("fault_at_rest");
    }
    if (unsafe_temperature) { result = xl_sensor::Result::skipped; reason = PSTR("maxtemp_stop"); }
    disable_heater();
    if (repeated_fault) { report_sample(); report_history(); }
    phase = Phase::finished;
    xl_sensor_show_result();
    printf_P(PSTR("XL_SENSOR stage=result source=%u result=%u x_events=%u y_events=%u reason=%S heaters=off restart=%S\n"),
        affected,uint8_t(result),axis_events[0],axis_events[1],reason,
        selftest && !get_temp_error() ? PSTR("not_required") : PSTR("required"));
}

bool xl_sensor_selftest(uint8_t source) {
    if (source > 1 || phase != Phase::idle || IsStopped() || get_temp_error() || printJobOngoing()
        || homing_flag || mbl.active || !heaters_off() || current_temperature[0]>=40 || current_temperature_bed>=40
        || !axis_known_position[0] || !axis_known_position[1] || !axis_known_position[2]) return false;
    selftest = true;
    affected = source;
    fault_sources = 0;
    initial_abrupt = false;
    axis_events[0] = axis_events[1] = 0;
    result = xl_sensor::Result::skipped;
    phase = Phase::pending;
    xl_sensor_run();
    bool ready = false;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        selftest = false;
        if (!get_temp_error()) { phase = Phase::idle; ready = true; }
    }
    if (ready) {
        lcd_reset_alert_level();
        lcd_setstatuspgm(_T(result == xl_sensor::Result::not_reproduced ? MSG_XL_THERM_OK : MSG_XL_THERM_ABORTED));
        SERIAL_ECHOLNPGM("XL_SENSOR stage=ready restart=not_required heaters=off");
    }
    return true;
}
#endif
