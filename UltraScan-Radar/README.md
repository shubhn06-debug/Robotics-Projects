# UltraScan Radar

**Project 23 | Robotics · Servo scanning · Ultrasonic proximity visualization**

UltraScan Radar is an Arduino Uno-based environmental scanning prototype that commands a servo to sweep an ultrasonic range sensor across a nominal 0–180° arc. It displays the latest distance and commanded scan angle through a monochrome OLED radar-style interface, with threshold-based LED and buzzer feedback.

**Developer:** Shubh Nair  
**Validation:** Successful firmware compilation and physical hardware testing confirmed by the developer.

## Features

- Repeated forward and reverse servo commands across 0–180°.
- Two-degree commanded scan increments.
- Ultrasonic pulse-echo distance estimation using an HC-SR04.
- SH1106 OLED radar-style rings, moving scan line, current object dot and numeric distance.
- Three-stage LED and audible proximity indication.
- Animated startup screen and ascending startup tone sequence.
- Standalone operation without network connectivity.

## System architecture

```text
Arduino Uno
   |
   +--> D6: SG90 servo command --> Scanning sensor mount
   |
   +--> D9/D10: HC-SR04 TRIG/ECHO --> Distance estimate
   |
   +--> Hardware I2C: SH1106 OLED --> Current scan visualization
   +--> D3: Buzzer --> Audible indication
   +--> D4/D5/D7: Red / yellow / green LEDs
```

Each loop commands the current servo angle, obtains a distance reading, evaluates the LEDs and buzzer, draws the OLED, updates the angle and waits 25 ms. The angle stored in software is a commanded value rather than a measurement of the servo's physical position.

## Original sensing and scan configuration

| Parameter | Setting |
| --- | --- |
| Commanded scan arc | 0–180°, then reverse |
| Angle increment | 2° |
| Ultrasonic trigger pulse | 10 µs HIGH after 2 µs LOW |
| Echo timeout | 25,000 µs |
| Distance formula | Integer estimate from duration × 0.034 / 2 |
| Invalid / greater-than-200 reading | Replaced with 200 cm |
| Object-dot condition | Distance strictly below 80 cm |
| End-of-loop delay | 25 ms |

The fixed conversion and maximum substituted distance are original demonstration settings, not measured accuracy or range guarantees.

## Indicator thresholds

| Returned distance | Original OLED label | LED | Buzzer |
| --- | --- | --- | --- |
| Below 15 cm | DANGER | Red | 2,000 Hz; 40 ms on and 40 ms off |
| 15 to below 40 cm | WARN | Yellow | 1,200 Hz; 100 ms on and 100 ms off |
| 40 cm and above | SAFE | Green | Silent |

These status names are programmed labels only. A failed or timed-out ranging attempt is represented by 200 cm and can produce SAFE and a green LED. This device is not a safety-rated obstacle warning or collision prevention system.

## OLED interface

The full-buffer SH1106 128×64 interface draws three rings, a trigonometric scan line and a distance dot when the current estimate is below 80 cm. Signal bars are selected using distance thresholds; they do not represent measured signal strength. The object dot is redrawn from the current reading, not maintained as a persistent obstacle map.

The startup interface draws an initialization progress bar accompanied by generated tones. It is retained as supplied.

## Hardware and firmware

- [Original UltraScan_Radar.ino](Firmware/UltraScan_Radar/UltraScan_Radar.ino)
- [Component inventory](Components.md)
- [GPIO mapping](Pin_Connections.md)

The supplied source identifies Arduino Uno, HC-SR04, SG90, a 1.3-inch OLED, buzzer and red/yellow/green LEDs. Exact breakout variants, electrical supply details, mechanical mount and physical wiring were not provided.

## Dependencies

- Arduino IDE with a compatible Arduino Uno board package.
- `Wire.h` for hardware I2C.
- Compatible U8g2 library providing the SH1106 128×64 full-buffer hardware I2C constructor.
- Compatible Servo library providing servo attachment and position commands.
- Arduino core functions for digital I/O, ultrasonic pulse timing, tone, numeric mapping, delays and trigonometry.

Exact board core, Servo and U8g2 versions used in original testing were not supplied.

## Setup

1. Open the Arduino sketch and install compatible U8g2 and Servo libraries if not already available in the chosen Arduino environment.
2. Select the actual Arduino Uno or verified compatible board and upload port.
3. Mount the ultrasonic sensor on a suitable servo bracket, checking that the intended scan arc is mechanically unobstructed.
4. Verify component signal levels, servo power requirements, buzzer interface and LED resistor requirements. Wire the confirmed signals using [Pin_Connections.md](Pin_Connections.md).
5. Compile and upload the sketch. Keep the moving sensor/servo mount clear during demonstration.
6. Observe the initialization display and the forward/reverse scanning behavior.
7. Use controlled demonstration objects at different distances and observe the numeric estimate, current object dot and threshold indicators.

## Limitations

- This is ultrasonic scanning, not radio-frequency radar. It does not provide continuous 360° coverage or a retained object map.
- No servo position feedback or explicit settling delay is used before reading the sensor. Actual sensor direction may differ from the commanded angle, especially during movement.
- Timeouts, zero and out-of-range readings are substituted with 200 cm. There is no independent validity indication, and the SAFE label can be misleading when no reliable echo is obtained.
- Ultrasonic echo response depends on object geometry, surface, environment and mechanical orientation. No calibration or independent measurement accuracy is provided.
- Blocking buzzer delays and ultrasonic pulse waiting change sweep timing depending on readings; the actual scan rate is not fixed.
- The original startup fill width is i - 4, including a negative initial value and later widths extending beyond the defined bar. This possible drawing artifact is documented without modifying the source.
- No persistent tracking, sensor fusion, automatic navigation or wireless communication is implemented.
- No independent firmware compilation, mechanical/electrical inspection, physical retest or safety validation was performed during publication.

## Verification

| Check | Result |
| --- | --- |
| Arduino firmware compilation | Successful — developer confirmed |
| Physical hardware testing | Successful — developer confirmed |
| Static source review | Pin assignments, original sweep and thresholds retained |
| Credential review | No network or access credentials in the source |

## Skills demonstrated

Robotics prototyping, embedded C/C++, servo actuation, ultrasonic pulse-echo measurement, trigonometric display rendering, I2C OLED interfacing, threshold-based feedback and sensor/actuator integration.

## Version history

See [CHANGELOG.md](CHANGELOG.md). The original servo sweep, sensing, OLED graphics, LED thresholds, buzzer behavior and startup animation are retained without intentional source modifications.
