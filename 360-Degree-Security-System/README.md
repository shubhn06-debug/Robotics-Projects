# 360° Security System

**Warehouse Perimeter Radar — ESP32 standalone AP edition**

A model-scale security and occupancy-monitoring prototype with a servo-mounted front ultrasonic sensor, three fixed HW-870 proximity inputs, two IR entry/exit inputs, a local OLED display and an ESP32-hosted animated radar dashboard. This is the updated source release of the earlier 360° Security System project.

**Achievement:** the earlier 360° Security System prototype received third prize in a model-making competition. This achievement is attributed to the earlier project, not a separate award for the updated Warehouse Perimeter Radar firmware.

## Features

- Front HC-SR04 ultrasonic sensing with a servo-driven 0–90° sweep.
- Left, right and rear HW-870 proximity monitoring, visualized on a 360° radar-style display.
- Two active-low IR inputs for intrusion detection and entry/exit counting.
- Current occupancy, total-entry and total-exit counters.
- Touch and browser-based arm/disarm controls.
- Pulsed buzzer alarm triggered only by armed IR breach logic; spatial sensors and the AI hook do not activate it.
- 128 × 64 SH1106 OLED displaying local states, readings and alarm status.
- High-DPI, embedded browser dashboard with client count, uptime and recent alert events.
- Standalone ESP32 Wi-Fi access point and local HTTP API; no internet connection required.

## Architecture

```
Front HC-SR04 + servo -----+
Left/right/back HW-870 ----+--> ESP32 ---> Radar dashboard / HTTP JSON
Entry/exit IR sensors -----+      |  \--> SH1106 OLED
Touch arm/disarm ----------+      |
                           Armed IR alarm --> buzzer
```

## Project files

| File | Purpose |
| --- | --- |
| [warehouse_radar.ino](Firmware/warehouse_radar/warehouse_radar.ino) | Original firmware and embedded HTML/CSS/JS |
| [config.h](Firmware/warehouse_radar/config.h) | Original GPIO, Wi-Fi and sensor/servo configuration |
| [README.txt](Firmware/warehouse_radar/README.txt) | Original setup guide with password placeholder |
| [Components.md](Components.md) | Updated component inventory |
| [Pin_Connections.md](Pin_Connections.md) | Source-defined signal connections |
| [CHANGELOG.md](CHANGELOG.md) | Publication history |

The three source-package files retain their matching Arduino sketch folder. Only the old shared access point password was replaced with an identical public placeholder in all three files.

## Setup

1. Install Arduino IDE with the Espressif Arduino-ESP32 board package and select **ESP32 Dev Module** (or the exact compatible board used in the prototype).
2. Install ESP32Servo, ArduinoJson v6.x, Adafruit GFX Library, Adafruit SH110X and their required dependencies (including Adafruit BusIO as applicable). WiFi, WebServer and Wire are provided by the ESP32 core.
3. Review [Pin_Connections.md](Pin_Connections.md) and the original [README.txt](Firmware/warehouse_radar/README.txt). Check actual sensor and servo electrical specifications, input levels and supply requirements before connecting hardware.
4. Open `Firmware/warehouse_radar/warehouse_radar.ino` in Arduino IDE. Replace `REPLACE_WITH_YOUR_OWN_PASSWORD` locally in config.h with a unique private password; use the same local value for the fallback in the sketch if customizing it. Do not commit the private password.
5. Compile and upload. Serial diagnostics use 115200 baud.
6. Connect to the `WarehouseRadar` access point with your configured password, then open the address printed in Serial Monitor (the original guide uses `http://192.168.4.1`).
7. Validate sensor polarity, servo travel, occupancy edges, touch arming and independent buzzer behavior on the assembled model.

Exact tested core and library versions were not supplied.

## Configuration and behavior

| Parameter | Value in original config |
| --- | --- |
| OLED | 128 × 64, address 0x3C |
| Front servo sweep | 0–90°, 5° steps, 60 ms scheduled interval |
| Ultrasonic timeout / display limit | 15000 µs / 200 cm |
| HW-870 mode | Digital by default; optional analog configuration |
| Digital HW-870 display mapping | 15 cm indicated when detected, 200 cm otherwise |
| Occupancy debounce | 800 ms per input |
| Touch debounce | 250 ms |
| Buzzer pulse/gap | 150 ms / 150 ms |
| Recent event buffer | 8 entries, volatile |
| Dashboard polling | 220 ms nominal |

The ultrasonic read uses an echo timing calculation and caps its reported value. The fixed HW-870 inputs are not calibrated ranging sensors: digital mode uses illustrative distance values, and analog mode maps ADC readings to the display scale. The displayed angles are calculated from the front servo angle and 90-degree offsets for all four channels; fixed sensors do not physically rotate with that angle. The graphical radar is not proof of continuous 360° detection coverage.

## Intrusion alarm and occupancy

The original logic activates the pulsed buzzer when the system is armed and either IR input is breached. Ultrasonic distances, HW-870 values and the unimplemented Edge Impulse inference hook do not activate the alarm. Startup and touch disarm also explicitly drive the buzzer low.

The IR1 and IR2 falling edges separately increment entry and exit totals, and occupancy cannot go below zero. Counters are not a direction-disambiguating people-counting system and reset when the device restarts.

| HTTP endpoint | Method | Purpose |
| --- | --- | --- |
| `/` | GET | Embedded dashboard |
| `/api/data` | GET | Sensor values, states, counters, uptime and alert history |
| `/api/toggle-arm` | POST | Toggle armed state |

## Verification and limitations

- **Developer-tested:** Shubh Nair confirms successful compilation and physical hardware testing of this updated version.
- **Publication checks:** embedded dashboard JavaScript passed a Node.js syntax check. Full firmware compilation, physical testing and calibration were not independently repeated for this upload.
- Educational security prototype, not a certified intrusion, life-safety or warehouse protection system. Real detection coverage and reliability depend on placement and calibration.
- The Edge Impulse hook is a stub; no trained model or active ML inference is supplied.
- The servo scheduler uses non-blocking timing, but the ultrasonic pulse measurement can block until its timeout. Exact frame and response timing varies.
- Occupancy counters and alert history are stored in RAM. Debounced edge counting can miss or miscount simultaneous/repeated events.
- The dashboard's arming endpoint has no separate authentication or encryption. Use only a private model network with a unique configured password; the firmware also prints that password over Serial, so avoid sharing diagnostic logs containing it.
- Touch input and IR sensors are interpreted as active low; confirm module polarity. Side/rear sensing is proximity-only and should not be treated as measured distance.
- Preserve original behavior: no logic, dashboard styling, GPIO assignments or alarm policy were modified.

