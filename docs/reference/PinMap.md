# Bench Pin Map — Rev A / `POWER_CHOKED_V1`

This is the **assembled-board** contract reconciled against the 2026-08-13 schematics. It is intentionally narrower than the host configuration model: the 42 virtual slot mappings remain valid even where the physical board has no ADC path for a control.

|   Teensy pin | Net / role      | Firmware behavior                                                           |
| -----------: | --------------- | --------------------------------------------------------------------------- |
|        0 / 1 | MIDI RX / TX    | DIN and TRS MIDI interface                                                  |
|          2–5 | `MUXR1`–`MUXR4` | row-mux address outputs                                                     |
|            6 | `LED`           | WS2812 data                                                                 |
|            7 | `MRC_OLD`       | disconnected after the analog-input bodge; pin 7 is not ADC-capable         |
|         8–11 | `MUXC1`–`MUXC4` | column/control-mux address outputs                                          |
| 14–17, 20–21 | `E1`–`E6`       | envelope ADC inputs A0–A3, A6–A7                                            |
|      18 / 19 | `SDA` / `SCL`   | OLED I²C; never used as mux ADC inputs                                      |
|      22 / A8 | `MRR`           | output driving the selected button-matrix row; never used as VREF ADC input |
|           23 | status LED      | indicator output                                                            |
|     24 / A10 | `MRC`           | bodge target; digital matrix/control reads plus ADC reads for MAIN/FP1/FP2  |

## Input topology

- The 42-button panel is a 7×6 matrix. `MRR` selects/drives one row at a time; `MRC` reads a selected column. Matrix buttons are active-low, with column pull-ups shown on sheet 1.
- `CTRL1`–`CTRL6` occupy column/control-mux channels 6–11 and are active-high, with 10 kΩ pulldowns shown on sheet 2.
- `MAIN`, `FP1`, and `FP2` occupy channels 12–14 of that mux. The required hardware correction isolates `MRC` from pin 7 and jumps it to pin 24 / A10, allowing the same common to serve digital switch scans and ADC reads.
- The 42 virtual slot controls and their saved MIDI mappings remain host/protocol concepts. The assembled Rev A board has no verified ADC-routed 42-slot-pot mux path.
- `VREF` is used by the envelope circuits but has no verified dedicated ADC route to the Teensy. Firmware retains its calibrated/default reference rather than sampling A8/MRR as VREF.

`MRC` includes R95 (220 Ω) in series and C77 (4.7 nF) to ground. Firmware allows 60 µs after every mux-address change before reading `MRC`; verify full-range, independent pot response on the assembled board.

## Sources and limits

Evidence: supplied schematic sheets `SCH_MOAR_Schematic_1-PWR-BUTTON-LED_2026-08-13.png` and `SCH_MOAR_Schematic_2-INTERFACE-MIDI-CNTRL_2026-08-13.png`. Exact PCB connectivity remains subject to low-current bench confirmation. Do not change `POWER_CHOKED_V1` or increase LED limits based on this document.

## MN42v4 controller interface (separate from Rev A)

MN42v4 no longer mounts a Teensy 4.0 directly. The controller interface is split across two 2×8 headers:

- `JCTRL1` pins 1–16 carry MCU pins 0–15 (MIDI RX/TX, row select 1–4, LED, column read, column select 1–4, two NC, EF1–2); pins 13 and 14 are intentionally unconnected.
- `JCTRL2` pins 1–8 carry MCU pins 16–23 (EF3–4, SDA, SCL, EF5–6, row read, status LED). Pins 9–16 carry `3VDC`, `GND`, `TPWR`, `USB_D+`, `USB_D-`, `USB_VBUS_SENSE`, `GND`, and `3VDC`.

The USB-C connectors have separate roles:

- `J_PWR` is the board-power input. Its VBUS pins feed `USB_PWR_RAW`, then `F_USB`, then `TPWR`.
- `J_MIDI` is the USB-device/MIDI data port. Its VBUS pins connect only to `USB_VBUS_SENSE`; they do not feed `TPWR` or `3VDC`.
- Both receptacles use independent 5.1 kΩ CC pull-downs. `J_MIDI` D+/D− pass through `U_ESD` before reaching the controller interface.
