# GPIO mapping

| Peripheral | Signal | Controller pin |
| --- | --- | --- |
| Left/right servo | Command | D9 |
| Up/down servo | Command | D10 |
| MPU6050 | Hardware I2C SDA | A4 (if Arduino Uno R3) |
| MPU6050 | Hardware I2C SCL | A5 (if Arduino Uno R3) |

D9 and D10 are explicitly confirmed by the supplied sketch. The MPU6050 uses the default I2C interface via the driver, with no explicit SDA/SCL assignments; A4/A5 are conditional on an Uno R3. Verify the actual board pinout.

The source centers both servo commands at 90° upon startup. It commands software angles between 0° and 180° after initialization. These are control signals only, not servo power connections or measured mechanical positions. Select an appropriate servo power arrangement according to actual current/voltage requirements and share a reference ground where required by the signal interfaces. Verify mechanical travel and keep the moving assembly clear while testing.

Supply and ground pin connections, breakout logic-level requirements, physical servo connector orders and sensor mounting orientation were not specified in the source; follow the actual component documentation.
