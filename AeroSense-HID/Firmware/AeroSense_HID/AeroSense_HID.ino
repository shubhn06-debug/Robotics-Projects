#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <BleMouse.h>
#include <esp_sleep.h> // Required for Deep Sleep functions

// Create objects for the sensor and Bluetooth mouse
Adafruit_MPU6050 mpu;
// Updated Name and Manufacturer for the retail kit
BleMouse bleMouse("AeroSense_HID", "AeroKits", 100);

// Hardware I2C pins for ESP32-C3 Super Mini
#define SDA_PIN 8
#define SCL_PIN 9

// Touch Sensor Signal Pins
#define LEFT_CLICK_PIN 4
#define RIGHT_CLICK_PIN 5

// --- TUNING & FILTER VARIABLES ---
const int deadzone = 2;              
const float sensitivity = 1.2;       
const float smoothingFactor = 0.2;   

// --- SLEEP TIMEOUT VARIABLES ---
unsigned long lastActivityTime = 0;
// 3 minutes in milliseconds (3 * 60 * 1000)
const unsigned long sleepTimeout = 180000; 

// Variables to store the running averages for the filter
float smoothedGyroX = 0;
float smoothedGyroZ = 0;

void setup() {
  Serial.begin(115200);

  // Anchor the pins to LOW so they don't float and trigger false clicks
  pinMode(LEFT_CLICK_PIN, INPUT_PULLDOWN);
  pinMode(RIGHT_CLICK_PIN, INPUT_PULLDOWN);

  // Initialize I2C with the specific C3 pins
  Wire.begin(SDA_PIN, SCL_PIN);

  // Initialize MPU6050
  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip. Check wiring!");
    while (1) { delay(10); } 
  }
  
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  bleMouse.begin();
  Serial.println("Bluetooth Air Mouse started. Ready to pair!");

  // Initialize the activity timer as soon as the device boots
  lastActivityTime = millis();
}

void loop() {
  if (bleMouse.isConnected()) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    // 1. Read the raw gyroscope values and scale them
    float rawGyroX = g.gyro.x * 10;
    float rawGyroZ = g.gyro.z * 10;

    // 2. Apply the Exponential Moving Average (EMA) Filter
    smoothedGyroX = (rawGyroX * smoothingFactor) + (smoothedGyroX * (1.0 - smoothingFactor));
    smoothedGyroZ = (rawGyroZ * smoothingFactor) + (smoothedGyroZ * (1.0 - smoothingFactor));

    int moveX = 0;
    int moveY = 0;
    bool activityDetected = false; // Flag to check if we should reset the sleep timer

    // 3. Apply deadzone and sensitivity
    if (abs(smoothedGyroZ) > deadzone) {
      moveX = -1 * (smoothedGyroZ * sensitivity); 
      activityDetected = true;
    }

    if (abs(smoothedGyroX) > deadzone) {
      moveY = smoothedGyroX * sensitivity;
      activityDetected = true;
    }

    if (moveX != 0 || moveY != 0) {
      bleMouse.move(moveX, moveY);
    }

    // --- ANCHORED TOUCH SENSOR LOGIC ---
    
    // Handle Left Click 
    if (digitalRead(LEFT_CLICK_PIN) == HIGH) {
      activityDetected = true;
      if (!bleMouse.isPressed(MOUSE_LEFT)) {
        bleMouse.press(MOUSE_LEFT);
      }
    } else {
      if (bleMouse.isPressed(MOUSE_LEFT)) {
        bleMouse.release(MOUSE_LEFT);
      }
    }

    // Handle Right Click
    if (digitalRead(RIGHT_CLICK_PIN) == HIGH) {
      activityDetected = true;
      if (!bleMouse.isPressed(MOUSE_RIGHT)) {
        bleMouse.press(MOUSE_RIGHT);
      }
    } else {
      if (bleMouse.isPressed(MOUSE_RIGHT)) {
        bleMouse.release(MOUSE_RIGHT);
      }
    }

    // --- SLEEP TIMER LOGIC ---
    
    // If the mouse moved or clicked, reset the countdown clock
    if (activityDetected) {
      lastActivityTime = millis(); 
    }

    // If 3 minutes pass with absolutely no movement or clicks, go to sleep
    if (millis() - lastActivityTime > sleepTimeout) {
      Serial.println("No activity for 3 minutes. Entering Deep Sleep...");
      
      // Configure the Left Click touch sensor (GPIO 4) to wake the ESP32-C3 up when touched
      esp_deep_sleep_enable_gpio_wakeup(1ULL << LEFT_CLICK_PIN, ESP_GPIO_WAKEUP_GPIO_HIGH);
      
      // Shut down the processor
      esp_deep_sleep_start();
    }

    delay(10); 
  } else {
    // If Bluetooth is NOT connected, still track time so the battery doesn't drain in your bag
    if (millis() - lastActivityTime > sleepTimeout) {
      Serial.println("No Bluetooth connection for 3 minutes. Entering Deep Sleep...");
      esp_deep_sleep_enable_gpio_wakeup(1ULL << LEFT_CLICK_PIN, ESP_GPIO_WAKEUP_GPIO_HIGH);
      esp_deep_sleep_start();
    }
    
    // Slow down the loop when not connected to save a little power while waiting to pair
    delay(500); 
  }
}
