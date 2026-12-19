#pragma once

// ---------------------------------------------------------------------------
// ESP32 Access Point (Own Wi-Fi)
// ---------------------------------------------------------------------------
#define AP_SSID      "WarehouseRadar"
#define AP_PASSWORD  "REPLACE_WITH_YOUR_OWN_PASSWORD"       // Minimum 8 characters

// ---------------------------------------------------------------------------
// OLED Display (1.3" SH1106 I2C)
// ---------------------------------------------------------------------------
#define OLED_WIDTH   128
#define OLED_HEIGHT  64
#define OLED_ADDR    0x3C
#define PIN_I2C_SDA  21
#define PIN_I2C_SCL  22

// ---------------------------------------------------------------------------
// Front Ultrasonic (HC-SR04) + Left/Right/Back HW-870 (TCRT5000)
// Note: GPIO 34, 35, 36 are ADC1 input-only pins (safe with Wi-Fi AP active)
// ---------------------------------------------------------------------------
#define PIN_TRIG         5
#define PIN_ECHO_1       18            // Front Ultrasonic ECHO (use 5V->3.3V divider)

#define PIN_HW870_LEFT   34
#define PIN_HW870_RIGHT  35
#define PIN_HW870_BACK   36            // GPIO 36 / VP

// 0 = 3-pin digital HW-870 (OUT pin) | 1 = 4-pin analog HW-870 (AO pin)
#define HW870_USE_ANALOG       0
#define HW870_DETECT_CM        15      // Distance shown when digital HW-870 triggers

#define ULTRASONIC_TIMEOUT_US  15000   // ~250 cm max wait
#define ULTRASONIC_MAX_CM      200     // Matches dashboard MAX_CM scale
#define SENSOR_ANGLE_OFFSET    90.0f   // 4 sensors spaced 90 deg apart

// ---------------------------------------------------------------------------
// 2x IR Intrusion / Occupancy Sensors (GPIOs with internal pull-up)
// ---------------------------------------------------------------------------
#define PIN_IR_1     32
#define PIN_IR_2     33
#define OCCUPANCY_DEBOUNCE_MS  800

// ---------------------------------------------------------------------------
// Buzzer & Touch Override
// ---------------------------------------------------------------------------
#define PIN_BUZZER            25
#define BUZZER_PULSE_MS       150
#define BUZZER_PULSE_GAP_MS   150

#define PIN_TOUCH             26

// ---------------------------------------------------------------------------
// Turret Servo
// ---------------------------------------------------------------------------
#define PIN_SERVO               13
#define SERVO_PULSE_MIN_US      500
#define SERVO_PULSE_MAX_US      2400
#define SWEEP_MIN_DEG           0
#define SWEEP_MAX_DEG           90
#define SWEEP_STEP_DEG          5
#define SWEEP_STEP_INTERVAL_MS  60
