"""Run with python3 test/test_oled.py; capture the vendored driver's command stream."""
from pathlib import Path
import subprocess
import tempfile

lib = Path(__file__).resolve().parents[1] / 'lib/Adafruit_SSD1306-master'
source = (lib / 'Adafruit_SSD1306.cpp').read_text()
header = (lib / 'Adafruit_SSD1306.h').read_text()
init = source.split('// Init sequence', 1)[1].split('TRANSACTION_END', 1)[0]
window = source.split('::display(void)', 1)[1].split('TRANSACTION_START', 1)[1].split('#if defined(ESP8266)', 1)[0]
commands = header[header.index('#define SSD1306_MEMORYMODE'):header.index('#define SSD1306_ACTIVATE_SCROLL')]
probe = commands + """
#include <cstdio>
#include <cstdint>
#define PROGMEM
void ssd1306_command1(uint8_t c) { putchar(c); }
void ssd1306_commandList(const uint8_t *p, int n) { fwrite(p, 1, n, stdout); }
int main() {
    int WIDTH = 128, HEIGHT = 64, vccstate = SSD1306_SWITCHCAPVCC, contrast;
""" + init + window + "}"

with tempfile.TemporaryDirectory() as tmp:
    exe = tmp + '/oled'
    for flags in ([], ['-DMN42_SSD1309']):
        subprocess.run(['c++', '-std=c++11', *flags, '-x', 'c++', '-', '-o', exe],
                       input=probe, text=True, check=True)
        data = subprocess.check_output([exe])
        assert (bytes.fromhex('8d 14') in data) == (not flags), data.hex()
        assert bytes.fromhex('20 00') in data
        assert data.endswith(bytes.fromhex('af 22 00 07 21 00 7f' if flags else 'af 22 00 ff 21 00 7f'))
