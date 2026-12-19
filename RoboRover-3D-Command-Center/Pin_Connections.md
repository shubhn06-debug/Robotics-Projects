# ESP8266 GPIO mapping

This table preserves exact signal assignments from the provided sketch. D labels correspond to the source comments; the exact board variant is unconfirmed.

## L298N motor control

| Driver signal | ESP8266 GPIO | NodeMCU-style label |
| --- | ---: | --- |
| IN1 | 5 | D1 |
| IN2 | 4 | D2 |
| IN3 | 0 | D3 |
| IN4 | 2 | D4 |

The sketch uses four digital direction signals. ENA/ENB configuration and motor power wiring are not specified in the source.

## Ultrasonic sensor signals

| Sensor | Signal | ESP8266 GPIO | NodeMCU-style label |
| --- | --- | ---: | --- |
| Center | TRIG | 14 | D5 |
| Center | ECHO | 12 | D6 |
| Left | TRIG | 13 | D7 |
| Left | ECHO | 15 | D8 |
| Right | TRIG | 16 | D0 |
| Right | ECHO | 3 | RX |

## Hardware checks

- GPIO0, GPIO2 and GPIO15 are boot-related pins. Connected peripherals must not interfere with required startup states.
- GPIO3 is UART RX and can conflict with an onboard serial adapter or programming.
- Verify actual sensor output voltage and ESP8266 input compatibility before wiring; the sensor models are not supplied.
- Confirm driver enable configuration, motor load ratings and the correct supply and ground reference for the actual modules.
- Test with motors de-energized first and verify original physical direction mappings before operating.

Reference: [ESP8266 boot mode selection](https://docs.espressif.com/projects/esptool/en/latest/esp8266/advanced-topics/boot-mode-selection.html).
