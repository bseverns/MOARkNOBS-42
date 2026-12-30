#pragma once

// The prototype INI inherits the v5 display flag from teensy40_v5.
#if defined(ARDUINO_TEENSY41) && defined(MN42_SSD1309)
#define MN42_V5_STATUS
#include "TimeUtils.h"
#include <stdint.h>

namespace V5Status {
inline bool run(uint32_t ms) { return ms % 1000 < 100; }

struct Pulse {
    uint32_t start = 0;
    bool lit = false;
    void trigger() {
        start = now();
        lit = true;
    }
    bool active(uint32_t ms) {
        if (ms - start >= 100)
            lit = false;
        return lit;
    }
};
inline Pulse rx, tx;

// Tap Serial1 below the parser so SysEx, clock and automatic Thru count, but USB does not.
struct DinPort {
    void begin(long baud) { Serial1.begin(baud); }
    int available() { return Serial1.available(); }
    int read() {
        int value = Serial1.read();
        if (value >= 0)
            rx.trigger();
        return value;
    }
    void write(uint8_t value) {
        if (Serial1.write(value))
            tx.trigger();
    }
};
} // namespace V5Status
#endif
