"""Hardware-free CI. Compile real firmware with GPIO, time and display peripherals replaced."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
fw = root / "firmware"


def section(path, start, end):
    text = (fw / path).read_text()
    i = text.index(start)
    return text[i:text.index(end, i) + len(end)] + "\n"


with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    compiler = [os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-I", tmp, "-I", "firmware/include"]

    def check(name, *args):
        print(f"Checking {name}", flush=True)
        exe = work / name
        subprocess.run([*compiler, *args, "-o", exe], cwd=root, check=True)
        subprocess.run([exe], check=True)

    subprocess.run([sys.executable, "firmware/test/test_oled.py"], cwd=root, check=True)
    check("v5-status", "firmware/test/test_v5_status.cpp")
    check("gesture-timing", "tools/button_gesture_timing_test.cpp")
    check("gesture-interpreter", "firmware/src/ButtonGestureInterpreter.cpp",
          "tools/button_gesture_interpreter_test.cpp")
    # These translation units also pull in Teensy-only libraries. Compile the actual
    # definitions, not a second copy of the pin map, debounce or startup policy.
    (work / "Arduino.h").write_text("""#pragma once
#include <stdint.h>
#include <stddef.h>
enum { LOW=0, HIGH=1, INPUT=0, OUTPUT=1, LED_BUILTIN=13, A0=14,A1,A2,A3,A4,A5,A6,A7 };
void digitalWriteFast(int,int);
void digitalWrite(int,int);
void pinMode(int,int);
uint32_t micros();
void yield();
""")
    debounce = section("src/Utility.cpp", "bool Utility::debounce(", "\n}")
    (work / "Utility.h").write_text("namespace Utility {\n" + debounce.replace("Utility::", "") + "}\n")
    (work / "board.inc").write_text(
        section("src/Globals.cpp", "HardwareConfig hwConfig =", "\n};")
        + section("src/Globals.cpp", "constexpr std::array<int, NUM_ENVELOPES> kEnvelopePins", ";")
        + section("src/Globals.cpp", "int envelopeAnalogPin(", "\n}")
        + section("src/Globals.cpp", "int envelopeIndexFromAnalogPin(", "\n}")
        + section("include/DisplayManager.h", "enum class DisplayInitResult", "\n};")
        + section("src/DisplayManager.cpp", "constexpr unsigned long kDisplayInitBudgetMs", ";"))
    (work / "display.inc").write_text(section("src/DisplayManager.cpp", "bool DisplayManager::begin()", "\n}"))
    for board, flags in [("legacy", ["-DMN42_SSD1309"]), ("v5", ["-DMN42_BOARD_V5"])]:
        check(board, *flags, "firmware/src/ButtonScanner.cpp", "firmware/src/Hardware/IO.cpp",
              "tools/firmware_components_test.cpp")
