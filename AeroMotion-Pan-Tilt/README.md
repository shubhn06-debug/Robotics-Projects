# AeroMotion Pan-Tilt Controller

**Project 25 | Robotics · MPU6050 · Dual-axis servo control**

AeroMotion Pan-Tilt Controller is a gesture-responsive robotic motion prototype that translates MPU6050 measurements into two servo commands. The left/right axis uses accumulated Z-axis gyroscope rotation, while the up/down axis uses direct Y-axis acceleration mapping.

**Developer:** Shubh Nair  
**Validation:** Successful firmware compilation and physical hardware testing confirmed by the developer.

## Features

- Dual-axis motion control using two independently commanded servos.
- MPU6050 accelerometer and gyroscope acquisition over I2C.
- Time-dependent Z-axis angular integration.
- Y-axis acceleration mapped directly to a servo position.
- Initial servo commands centered at 90°.
- Software angle command constraints from 0° to 180°.
- Live serial diagnostics at 9600 baud.
- Standalone operation without wireless connectivity.

## System architecture

```text
MPU6050 inertial sensor
          |
          | Hardware I2C
          v
Arduino-compatible controller
          |
          +--> Z gyroscope rate + elapsed time --> D9 servo (left/right)
          +--> Y accelerometer mapping         --> D10 servo (up/down)
          |
          +--> Serial Monitor: commanded Z / Y values
```

The firmware initializes both servos at 90°, starts the MPU6050 and records the time. If sensor initialization fails, it prints an error and stops progressing. In each loop it obtains new accelerometer, gyroscope and temperature events, calculates elapsed time, computes the two servo commands, constrains them, writes them to the servo objects and prints the command values.

## Motion-control logic

### Left/right axis (Z gyroscope)

```cpp
zAngle += g.gyro.z * 57.2958 * dt;
zAngle = constrain(zAngle, 0, 180);
```

The code converts gyroscope angular velocity (rad/s) to degrees per second using the factor 57.2958 and integrates it over the elapsed time in seconds. The accumulated value is initialized to 90°, then constrained to the command range.

### Up/down axis (Y acceleration)

```cpp
yAngle = map(a.acceleration.y * 10,
             -100, 100,
             0, 180);
yAngle = constrain(yAngle, 0, 180);
```

The code scales the Y-axis acceleration by ten and passes it to the Arduino integer range mapper. This is a direct numerical mapping from the acceleration component, not a calculation of physical inclination in degrees. Floating-point fraction precision is lost during the integer mapping. The resulting value is constrained to the same 0–180° command range.

The Adafruit MPU6050 example documents the accelerometer and gyroscope units; see the [MPU6050 Arduino guide](https://learn.adafruit.com/mpu6050-6-dof-accelerometer-and-gyro/arduino).

## Original settings

| Parameter | Setting |
| --- | --- |
| Left/right servo signal | D9 |
| Up/down servo signal | D10 |
| Initial commands | 90° for both axes |
| Software command range | 0–180° |
| Gyro conversion coefficient | 57.2958 |
| Y-axis mapping input | -100 to 100 after scaling by 10 |
| Serial rate | 9600 baud |
| Loop delay | 15 ms |

The commanded ranges are software settings, not measured mechanical travel. Exact servo response, loop rate and mounting orientation were not independently verified.

## Hardware and firmware

- [Original AeroMotion_Pan_Tilt.ino](Firmware/AeroMotion_Pan_Tilt/AeroMotion_Pan_Tilt.ino)
- [Component inventory](Components.md)
- [GPIO mapping](Pin_Connections.md)

The source specifies an MPU6050 and two Servo library objects. An Arduino Uno-class controller and suitable pan-tilt assembly are inferred. Exact board, servo models, mechanical mount, power system and tested wiring were not supplied.

## Dependencies

- Arduino IDE and the board package matching the actual controller.
- Adafruit MPU6050 library (`Adafruit_MPU6050.h`).
- Adafruit Unified Sensor (`Adafruit_Sensor.h`).
- Required transitive dependencies of the selected MPU6050 library version (including Adafruit BusIO where applicable).
- `Wire.h` for hardware I2C.
- Compatible Servo library (`Servo.h`).

Exact board-core and library versions used in the developer's original successful test were not provided.

## Setup and operation

1. Open the sketch in Arduino IDE and install compatible MPU6050, Unified Sensor and Servo libraries.
2. Select the actual controller and upload port. Check the MPU6050's actual breakout power and I2C requirements, servo electrical requirements, and mechanical travel.
3. Wire the controller-side signals using [Pin_Connections.md](Pin_Connections.md), and use a suitable servo power arrangement.
4. Keep moving parts clear; verify a safe mechanical mounting and orientation before powering both servos.
5. Compile and upload the sketch. Observe the initial centered servo commands.
6. Open Serial Monitor at 9600 baud and check for the MPU6050 Ready message.
7. Rotate and tilt the sensor slowly within the demonstration assembly's intended movement range. Observe both servo responses and the reported Z/Y command values.

The source initializes the servos before checking the MPU6050, so servo commands can be issued even when sensor startup subsequently fails.

## Limitations

- Z-axis angular integration can drift due to gyroscope offset, noise and accumulated numerical error.
- The Y-axis input includes gravity and motion-related acceleration; direct mapping is not a calibrated angle estimator.
- No sensor fusion, calibration, deadzone, recenter button, complementary/Kalman filter or application-level smoothing is implemented.
- The angle values are software commands, not actual servo positions. There is no position feedback or independent mechanical limit measurement.
- The code constrains command values but cannot guarantee that a particular servo or mounting assembly can safely travel the full nominal range.
- Servo library conversion of floating-point command values to integer angles can introduce quantization.
- The 15 ms loop delay is in addition to sensor acquisition, computation and serial output; the actual sampling interval is not fixed.
- No sensor-initialization recovery routine or automatic motion failsafe is implemented.
- No independent firmware compilation, sensor calibration, electrical/mechanical inspection or physical hardware retest was performed for portfolio publication.

## Verification

| Check | Result |
| --- | --- |
| Arduino firmware compilation | Successful — developer confirmed |
| Physical hardware testing | Successful — developer confirmed |
| Static source review | Original I2C sensing, axis mappings, time integration, angle constraints and servo assignments retained |
| Credential review | No network or access credentials present |

## Skills demonstrated

Robotics prototyping, embedded C/C++, inertial sensor interfacing, I2C, time-based gyroscope integration, numeric range mapping, dual-servo actuation and hardware/software integration.

## Version history

See [CHANGELOG.md](CHANGELOG.md). Original sensing, integration, mapping, servo commands and diagnostics are retained without intentional source modifications.
