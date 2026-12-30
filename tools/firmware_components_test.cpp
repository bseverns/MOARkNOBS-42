#include "ButtonScanner.h"
#include "Globals.h"
#include "Hardware/IO.h"
#include <cassert>
#include "board.inc"

// Decode the physical address lines independently of the scanner's lookup table.
static int pins[25], modes[25];
static uint32_t ticks, selected;
static int pressed = -1, reads, analogReads;
uint32_t micros() { return ticks++; }
void yield() {}
void pinMode(int pin, int mode) {
    assert(pin >= 0 && pin < 25);
    modes[pin] = mode;
}
void digitalWrite(int pin, int value) {
    assert(pin == 22 && modes[pin] == OUTPUT && value == LOW);
    pins[pin] = value;
}
void digitalWriteFast(int pin, int value) {
    assert(((pin >= 2 && pin <= 5) || (pin >= 8 && pin <= 11)) && modes[pin] == OUTPUT);
    pins[pin] = value;
    selected = ticks;
}
int address(int first) {
    int value = 0;
    for (int i = 0; i < 4; ++i)
        value |= pins[first + i] << i;
    return value;
}
int channel(int pin) {
    assert(pin == 24 && modes[pin] == INPUT && pins[22] == LOW);
    assert(ticks - selected > 60); // First micros() call samples the start tick.
    return address(8);
}
int digital(uint8_t pin) {
    const int col = channel(pin), row = address(2);
    assert(row < 7 && col < 12);
    ++reads;
    if (col < 6)
        return pressed == row * 6 + col ? LOW : HIGH;
    assert(row == 0);
    return pressed == 42 + col - 6 ? HIGH : LOW;
}
constexpr int pots[] = {0, 513, 1023};
int analog(uint8_t pin) {
    int col = channel(pin);
    assert(address(2) == 0 && col >= 12 && col <= 14);
    ++analogReads;
    return pots[col - 12];
}
void checkPanel() {
    hardware::ScopedDigitalReadProvider buttons(digital);
    hardware::ScopedAnalogReadProvider adc(analog);
    ButtonScanner scanner(hwConfig);
    modes[24] = -1;
    pins[22] = HIGH;
    ticks = UINT32_MAX - 30;
    scanner.initHardware();
    assert(scanner.controlPotsAvailable());
    auto scan = [&](unsigned long ms, int stable) {
        reads = analogReads = 0;
        for (int row = 0; row < 7; ++row) {
            auto range = scanner.scanNextMatrixRow(ms);
            assert(range.begin == row * 6 && range.end == row * 6 + 6);
            for (int i = range.begin; i < range.end; ++i)
                assert(scanner.readMatrixButton(i) == (pressed == i));
        }
        scanner.scanControlBank(ms);
        assert(reads == 48 && analogReads == 3);
        for (int i = 0; i < 3; ++i)
            assert(scanner.controlPotRaw(i) == pots[i]);
        for (int i = 0; i < 48; ++i)
            assert(scanner.isPressed(i) == (stable == i));
        assert(scanner.controlMask() == (stable < 42 ? 0 : 1 << (stable - 42)));
    };
    for (int i = 0; i < 48; ++i) {
        unsigned long t = i * 200;
        pressed = i;
        scan(t, -1);
        scan(t + 49, -1);
        scan(t + 50, i);
        pressed = -1;
        scan(t + 51, i);
        scan(t + 101, -1);
    }
    assert(!scanner.isPressed(48) && !scanner.readMatrixButton(42) && !scanner.controlPotRaw(3));
}

static bool ack, driverOK;
static unsigned long elapsedMs, driverMs;
static int starts, stops, failures;
unsigned long now() { return elapsedMs; }
bool displayAddressAcked(int addr) {
    assert(addr == 0x3c);
    return ack;
}
void shutdownDisplayWire() { ++stops; }
namespace DiagnosticRecord {
void recordDisplayInitFailures(int n) { failures = n; }
}
#define LOG_PRINTF(...) ((void)0)
constexpr int SSD1306_SWITCHCAPVCC = 2;
struct DisplayManager {
    struct {
        bool begin(int, int addr) {
            assert(addr == 0x3c);
            ++starts;
            elapsedMs += driverMs;
            return driverOK;
        }
        void clearDisplay() {}
        void display() {}
    } _display;
    int _i2cAddress = SSD1306_I2C_ADDRESS;
    bool _displayPresent = false, _initialized = false, _shadowValid = false;
    unsigned long _lastInitAttemptMs = 0, _lastInitDurationMs = 0, _lastDisplayPushMs = 0,
                  _lastFullRefreshMs = 0;
    uint32_t _displayInitFailureCount = 0;
    DisplayInitResult _lastInitResult = DisplayInitResult::NeverAttempted;
    void syncShadowBuffer() { _shadowValid = true; }
    bool begin();
};
#include "display.inc"

int main() {
    static_assert(OLED_WIDTH == 128 && OLED_HEIGHT == 64);
    assert(hwConfig.ledPin == 6 && NUM_LEDS() == 52);
#ifdef MN42_BOARD_V5
    assert(hwConfig.statusLedPin == 13);
#else
    assert(hwConfig.statusLedPin == 23);
#endif
    int inputs[] = {14, 15, 16, 17, 20, 21};
    for (int i = 0; i < 6; ++i)
        assert(envelopeAnalogPin(i) == inputs[i] && envelopeIndexFromAnalogPin(inputs[i]) == i);
    assert(envelopeAnalogPin(6) == -1 && envelopeIndexFromAnalogPin(24) == -1);
    checkPanel();
    DisplayManager d;
    assert(!d.begin() && d._lastInitResult == DisplayInitResult::NoI2CAck && !starts);
    ack = true;
    assert(!d.begin() && d._lastInitResult == DisplayInitResult::DriverBeginFailed);
    driverOK = true;
    driverMs = 121;
    assert(!d.begin() && d._lastInitResult == DisplayInitResult::Timeout);
    assert(stops == 3 && failures == 3 && !d._initialized);
    driverMs = 120;
    assert(d.begin() && d._initialized && d._shadowValid && d._lastInitResult == DisplayInitResult::Ok);
    ack = false;
    assert(!d.begin() && !d._initialized && !d._shadowValid && !d._displayPresent && failures == 4);
}
