# GPIO connections

These are the source-defined signal assignments for the ESP32-C3 Super Mini.

| Component signal | GPIO |
| --- | ---: |
| MPU6050 SDA | 8 |
| MPU6050 SCL | 9 |
| Left touch sensor OUT | 4 |
| Right touch sensor OUT | 5 |

The firmware uses Wire.begin(8, 9) and INPUT_PULLDOWN for both active-high touch inputs. GPIO4 also serves as the high-level deep-sleep wake-up input.

Verify the actual board and module pinouts, supported supply and logic levels, I2C pull-ups, startup pin requirements and ground connections before wiring. The left sensor must still be able to drive its wake signal during deep sleep. A complete physical power schematic was not supplied.

Reference: [ESP32-C3 sleep modes](https://docs.espressif.com/projects/esp-idf/en/v5.2/esp32c3/api-reference/system/sleep_modes.html).
