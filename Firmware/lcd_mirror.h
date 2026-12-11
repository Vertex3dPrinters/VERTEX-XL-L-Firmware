#pragma once
#include <stdint.h>
#include <string.h>

// Shadow only the HD44780 operations used by lcd.cpp; it never controls hardware.
struct LcdMirror {
    uint8_t cells[80] = {};
    uint8_t glyphs[64] = {};
    uint8_t address = 0, control = 4;
    bool cgram = false, increment = true;

    void write(uint8_t value, bool data) {
        if (!data) {
            if (value & 0x80) { address = value & 0x7f; cgram = false; }
            else if (value & 0x40) { address = value & 0x3f; cgram = true; }
            else if ((value & 0xf8) == 0x08) control = value & 7;
            else if ((value & 0xfc) == 0x04) increment = value & 2;
            else if (value == 1 || value == 2) {
                if (value == 1) memset(cells, ' ', sizeof(cells));
                address = 0; cgram = false;
            }
            return;
        }
        if (cgram) {
            glyphs[address] = value & 0x1f;
            address = (address + (increment ? 1 : -1)) & 0x3f;
        } else {
            if (address < 40) cells[address] = value;
            else if (address >= 0x40 && address < 0x68) cells[address - 0x40 + 40] = value;
            address = (address + (increment ? 1 : -1)) & 0x7f;
            if (increment && address == 0x28) address = 0x40;
            else if (increment && address == 0x68) address = 0;
            else if (!increment && address == 0x7f) address = 0x67;
            else if (!increment && address == 0x3f) address = 0x27;
        }
    }
};
