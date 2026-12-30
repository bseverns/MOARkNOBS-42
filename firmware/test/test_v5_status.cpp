// Run from firmware: c++ -std=c++17 -Iinclude test/test_v5_status.cpp -o "$TMPDIR/status" &&
// "$TMPDIR/status"
#ifndef ARDUINO
#include <cassert>
#include <cstdint>
#define ARDUINO_TEENSY41 1
#define MN42_BOARD_V5 1
static uint32_t clockMs;
unsigned long now() { return clockMs; }
struct {
    int incoming = -1;
    void begin(long) {}
    int available() { return incoming >= 0; }
    int read() {
        int b = incoming;
        incoming = -1;
        return b;
    }
    int write(uint8_t b) { return b != 0xff; }
} Serial1;
#include "V5Status.h"
int main() {
    V5Status::DinPort port;
    assert(V5Status::run(0) && V5Status::run(99) && !V5Status::run(100));
    assert(!V5Status::run(999) && V5Status::run(1000));
    assert(port.read() == -1);
    assert(!port.write(0xff));
    assert(!V5Status::rx.active(0) && !V5Status::tx.active(0));
    clockMs = UINT32_MAX - 49;
    Serial1.incoming = 0xf8;
    assert(port.available() && port.read() == 0xf8);
    assert(V5Status::rx.active(clockMs) && !V5Status::tx.active(clockMs));
    clockMs = 0;
    assert(port.write(0xf0)); // queued SysEx uses this same acceptance boundary
    assert(V5Status::rx.active(49) && V5Status::tx.active(49));
    assert(!V5Status::rx.active(50) && V5Status::tx.active(50));
    clockMs = 90;
    port.write(0);
    assert(V5Status::tx.active(189) && !V5Status::tx.active(190));
    assert(!V5Status::tx.active(91)); // no phantom flash a timer wrap later
}
#endif
