#pragma once

#ifdef MN42_BOARD_V5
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
    bool write(uint8_t value) {
        if (!Serial1.write(value))
            return false;
        tx.trigger();
        return true;
    }
};
} // namespace V5Status
#endif
