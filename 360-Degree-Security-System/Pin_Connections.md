# ESP32 GPIO map

These are the exact signal assignments from the supplied config.h; they are not an independently verified electrical schematic.

| Component | Signal | GPIO |
| --- | --- | ---: |
| SH1106 OLED | SDA | 21 |
| SH1106 OLED | SCL | 22 |
| Front HC-SR04 | TRIG | 5 |
| Front HC-SR04 | ECHO | 18 |
| Left HW-870 | OUT/AO | 34 |
| Right HW-870 | OUT/AO | 35 |
| Rear HW-870 | OUT/AO | 36 |
| IR1 entry/alarm | OUT | 32 |
| IR2 exit/alarm | OUT | 33 |
| Active buzzer | Control | 25 |
| Touch sensor | SIG | 26 |
| Turret servo | Signal | 13 |

I2C address: 0x3C. The source uses GPIO34/35/36 as inputs and configures IR and touch modules as active-low. The original guide specifies level adaptation for the HC-SR04 echo and a separate servo supply with common ground. Check actual module signal voltage, current and power requirements and appropriate driver/protection circuits before wiring. Full power schematics and physical mounting geometry are not supplied.

See the [original wiring guide](Firmware/warehouse_radar/README.txt).
