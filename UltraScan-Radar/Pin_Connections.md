# GPIO mapping

| Component | Signal | Arduino Uno pin |
| --- | --- | --- |
| HC-SR04 | TRIG | D9 |
| HC-SR04 | ECHO | D10 |
| SG90 | Servo command | D6 |
| Buzzer | Tone control | D3 |
| Red LED | Status output | D4 |
| Yellow LED | Status output | D5 |
| Green LED | Status output | D7 |
| SH1106 OLED | Hardware I2C SDA | A4 |
| SH1106 OLED | Hardware I2C SCL | A5 |

D3–D10 assignments as listed are explicitly confirmed by the source. The OLED hardware I2C pins A4/A5 apply to the Arduino Uno identified in the supplied source comments.

The LEDs are commanded HIGH when active; use appropriate individual series resistors. Verify a compatible buzzer interface, ultrasonic signal levels and OLED supply/logic levels. The servo command pin carries a control signal only, not the servo's power supply: use an appropriately rated power arrangement matching the actual servo and board requirements. Verify common reference ground where required. Check the mechanical mount and clear the moving sensor's path before powering or demonstrating it.

The source does not specify physical power/ground wiring or module connector orientation. These notes are signal-level guidance rather than independent verification of the tested assembly.
