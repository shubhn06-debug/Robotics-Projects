# RoboRover 3D Command Center

**ESP8266-based dual-mode object-following and manually controlled rover**

A small robotics prototype with three ultrasonic distance inputs, a dual-channel motor driver and a locally hosted browser control panel. The rover supports threshold-based autonomous following and manual directional commands. An animated CSS rover representation visualizes commanded motion.

## Features

- Three ultrasonic distance inputs: left, center and right.
- Automatic distance-based following and incremental turning.
- Manual forward, backward, left and right control over local Wi-Fi.
- Software stop button that switches to manual mode and commands all motor inputs low.
- Browser dashboard with animated CSS perspective rover and distance telemetry.
- Mouse and touch directional controls.
- Local ESP8266 access point and HTTP server; internet access not required.

## Architecture

```
Three ultrasonic sensors ---> ESP8266 ---> L298N motor driver ---> DC drive motors
                                 |
                          Local Wi-Fi AP
                                 |
                       Browser command center
```

The firmware uses C++/Arduino and embeds the HTML, CSS and JavaScript dashboard in program memory. The control panel polls telemetry approximately every 250 ms. The sensor-reading loop attempts readings at least 40 ms apart, with actual timing affected by pulse measurement and the blocking movement routines.

## Files

| File | Description |
| --- | --- |
| [Firmware](Firmware/RoboRover/RoboRover.ino) | Original rover sketch with configurable AP password placeholder |
| [Components.md](Components.md) | Hardware inventory based on the code |
| [Pin_Connections.md](Pin_Connections.md) | Motor driver and ultrasonic GPIO mappings |
| [CHANGELOG.md](CHANGELOG.md) | Publication history |

## Setup

1. Install Arduino IDE and the ESP8266 Arduino boards package; select the actual development board.
2. Use the ESP8266 core WiFi and WebServer libraries. No third-party JavaScript or additional firmware libraries are imported by the supplied sketch.
3. Review the [pin map](Pin_Connections.md) before connecting hardware. Verify voltage compatibility, power, motor-driver enable configuration and boot/UART pin behavior against the hardware specifications.
4. Open the matching-folder sketch. Set a unique private Wi-Fi AP password locally before flashing. Do not commit the private password.
5. Compile and upload with motor power isolated. Serial is configured for 115200 baud, but the sketch does not print its AP IP.
6. Connect a phone or laptop to `RoboRover_AP` and open the local network gateway address in the browser.
7. Before energizing motors, verify sensor readings and direction mappings with the hardware safely secured. Test the software stop and use an independent motor-power disconnect. The default firmware mode is automatic on boot.

## Control logic

### Automatic

The code prioritizes the center input, then left, then right. It advances in an 80 ms motor burst when the center input is greater than 15 cm and at most 25 cm; stops when a positive center reading is at most 15 cm; otherwise it selects a turn if an eligible side reading is greater than 15 cm and at most 25 cm. Turns use a 120 ms burst. Each burst is followed by a 100 ms pause. When none of the conditions applies the motor inputs are set low.

The ultrasonic conversion estimates distance in centimeters and returns 999 when `pulseIn` times out. This sentinel is not a measured 999 cm distance.

### Manual

The interface sends direction commands on press and a stop command on release. The motor output states are repeatedly applied by the main loop until another command changes the action. The original firmware intentionally uses different motor polarity/direction label mappings specific to its assembly. For example, `/data` maps distR to field l and distL to field r, and the automatic turn labels differ from the helper function names. These original mappings are preserved rather than inferred or corrected.

| Endpoint | Purpose |
| --- | --- |
| `/` | Browser dashboard |
| `/data` | Distance, mode and action JSON |
| `/setMode?m=auto` or `manual` | Switch mode and stop |
| `/setAct?a=F/B/L/R/S` | Command in manual mode |
| `/brake` | Software stop and switch to manual |

## Known limitations and safety

- Educational low-voltage rover, not a certified autonomous navigation or safety system.
- No connection-loss watchdog, command expiry or independent emergency stop is implemented; lost release requests can leave manual motion active. The software brake depends on the network and firmware responding, and does not guarantee active electrical braking.
- The firmware boots in automatic mode. Test only with the motor power isolated or the vehicle safely secured until the physical behavior is verified; keep an independently accessible power disconnect.
- Blocking pulse measurements and movement delays can increase HTTP response time. There is no collision-avoidance guarantee, and side-only following may move even when the center sensor is out of range.
- No additional web authentication, encryption or command validation is implemented. Use an isolated private demonstration network.
- The visualization displays reported action state, not measured position, orientation or speed. Actual physical directions depend on wiring and sensor orientation.
- The exact ultrasonic sensor models, supply requirements, motor count and driver/load ratings were not provided. Verify hardware before applying power; GPIO0, GPIO2 and GPIO15 affect ESP8266 boot behavior, while GPIO3 is UART RX.
- Source review and publication verification were completed; firmware compilation and physical hardware testing were not performed during this upload.

## Future improvements

Independent motor-power stop, fail-safe command timeout, startup in stopped manual mode, nonblocking sensing, explicit invalid-reading display, authenticated commands and validated sensor/drive orientation are potential improvements; they are not included in this source release.

## Reference

- [Espressif ESP8266 boot mode selection](https://docs.espressif.com/projects/esptool/en/latest/esp8266/advanced-topics/boot-mode-selection.html)
