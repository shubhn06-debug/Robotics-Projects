# AeroSense HID

**Gesture-controlled Bluetooth Low Energy air mouse with automatic deep sleep**

AeroSense HID is a portable hands-on embedded input-device prototype that maps hand rotation to computer cursor movement without a conventional desk surface. An ESP32-C3 Super Mini reads an MPU6050 gyroscope and two capacitive touch inputs, applies motion filtering and transmits mouse events using Bluetooth Low Energy HID.

## Features

- Wireless BLE mouse cursor control from X- and Z-axis gyroscope readings.
- Exponential moving average (EMA) smoothing, configurable sensitivity and deadzone.
- Touch-based left and right button press/release, including held-button dragging.
- Automatic deep sleep after more than three minutes without detected activity.
- GPIO4 active-high wake-up from deep sleep using the left-click touch signal.
- Reduced polling rate when Bluetooth is disconnected.
- Bluetooth name `AeroSense_HID`, manufacturer `AeroKits`.

## Architecture

```
MPU6050 (I2C) ------> ESP32-C3 ------> EMA/deadzone/sensitivity
Touch left/right ---> ESP32-C3 ------> BLE HID mouse reports
                            |
                   Inactivity timer / sleep
                            |
                    GPIO4 touch wake-up
```

## Technical settings

| Parameter | Firmware value |
| --- | --- |
| Gyroscope range | ±250 degrees/s |
| MPU6050 bandwidth | 21 Hz |
| EMA coefficient | 0.2 |
| Sensitivity | 1.2 |
| Deadzone | 2, in scaled gyroscope units |
| Raw gyroscope multiplier | 10 |
| Inactivity threshold | 180000 ms |
| Connected loop delay | 10 ms |
| Disconnected loop delay | 500 ms |
| Wake-up signal | GPIO4, active high |

The EMA computes the weighted blend of each new sample and previous filtered value. When the absolute filtered axis value exceeds the deadzone, the firmware scales Z into negative horizontal movement and X into vertical movement, then sends nonzero relative cursor deltas. The touch signals independently control the two BLE mouse buttons.

## Power management

During a connected session, qualifying movement or a held touch resets the activity timestamp. If the timestamp exceeds the timeout, the firmware configures GPIO4 high-level wake-up and enters deep sleep. While disconnected, it also checks the same timestamp and delays 500 ms between loop iterations. Wake-up starts the firmware again, including sensor and Bluetooth initialization; host reconnection depends on the Bluetooth stack and host.

The timeout is shared across connected and disconnected states, not a separate three-minute interval that restarts at disconnection.

## Files

| File | Description |
| --- | --- |
| [Firmware](Firmware/AeroSense_HID/AeroSense_HID.ino) | Original Arduino sketch |
| [Components.md](Components.md) | Hardware inventory |
| [Pin_Connections.md](Pin_Connections.md) | GPIO and I2C map |
| [CHANGELOG.md](CHANGELOG.md) | Publication history |

## Dependencies and setup

1. Install Arduino IDE and the Espressif Arduino-ESP32 board package. Select the ESP32-C3 board corresponding to the actual Super Mini hardware.
2. Install Adafruit MPU6050, Adafruit Unified Sensor and their dependencies, including Adafruit BusIO as required. Install an ESP32 BLE Mouse library that supplies the `BleMouse.h` API and supports the chosen ESP32-C3 core.
3. Wire the MPU6050 and the two touch sensor signals according to [Pin_Connections.md](Pin_Connections.md), checking module power and logic compatibility against their specifications.
4. Open the sketch in its matching Arduino folder, select the board/port, compile and upload. Serial output is configured at 115200 baud.
5. Open Bluetooth settings on a compatible computer and pair with `AeroSense_HID`.
6. Move the device to test relative cursor movement and touch the two sensors to validate the button mappings.
7. Verify the deep-sleep transition and touch wake-up separately, including host reconnection.

Exact Arduino core and external-library versions were not provided; reuse the versions from the developer's working environment if a newer combination is incompatible.

## Applications

Wireless presentation and desktop interaction, motion-based user interfaces, and assistive input-device prototyping. These are possible use cases, not validated accessibility or clinical claims.

## Verification and limitations

- **Developer-tested:** Shubh Nair confirms successful Arduino firmware compilation and physical hardware testing.
- **Portfolio publication:** source inspected and GitHub file contents verified; full toolchain compilation and physical testing were not independently repeated.
- The battery field is initialized to 100; no battery-level measurement or measured battery-life result is implemented.
- Motion mapping depends on orientation, gyro drift and the tuning constants; no automatic zero-rate calibration is implemented.
- A held touch counts as activity, including while held stationary. In disconnected mode the activity timer is not reset by touch or motion.
- Wake-up requires the left touch circuit to remain powered and deliver a suitable signal during sleep. The code does not check the wake-up configuration return value.
- If sensor initialization fails, the firmware waits indefinitely. There is no automatic sensor recovery.
- No exact library versions, enclosure details or battery/power design were provided. Host compatibility and battery life are not independently verified.

The original firmware functionality, comments, pin assignments, constants and Bluetooth identifiers have been preserved. Formatting escapes from chat were decoded into normal C++ source.

## Reference

- [Espressif ESP32-C3 sleep modes](https://docs.espressif.com/projects/esp-idf/en/v5.2/esp32c3/api-reference/system/sleep_modes.html)
