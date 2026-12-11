#pragma once
#include <stdint.h>

// Out-of-band knob frame: ESC, 'X', action (L/R/C), action XOR 255, newline.
struct LcdInputDecoder {
    uint8_t state = 0, action = 0;
    bool feed(uint8_t byte, uint8_t &result) {
        result = 0;
        if (byte == 27) { state = 1; return true; }
        if (!state) return false;
        if (state == 1) {
            state = byte == 'X' ? 2 : 0;
            return state;
        }
        if (state == 2) {
            if (byte != 'L' && byte != 'R' && byte != 'C') { state = 0; return false; }
            action = byte; state = 3;
        } else if (state == 3) {
            state = byte == uint8_t(action ^ 255) ? 4 : 0;
        } else {
            if (byte == '\n') result = action;
            state = 0;
        }
        return true;
    }
};

bool lcd_remote_receive(uint8_t byte);
