#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Servo.h>

Adafruit_MPU6050 mpu;

Servo servoZ;   // Left Right using Z-axis gyro
Servo servoY;   // Up Down using Y-axis tilt

float zAngle = 90;
float yAngle = 90;

unsigned long previousTime;

void setup() {

  Serial.begin(9600);

  servoZ.attach(9);   // Left Right
  servoY.attach(10);  // Up Down

  servoZ.write(90);
  servoY.write(90);

  if (!mpu.begin()) {
    Serial.println("MPU6050 not found");
    while (1);
  }

  Serial.println("MPU6050 Ready");

  previousTime = millis();
}

void loop() {

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // Time difference
  unsigned long currentTime = millis();
  float dt = (currentTime - previousTime) / 1000.0;
  previousTime = currentTime;

  // =========================
  // Z AXIS -> LEFT RIGHT
  // =========================

  zAngle += g.gyro.z * 57.2958 * dt;

  zAngle = constrain(zAngle, 0, 180);

  // =========================
  // Y AXIS -> UP DOWN
  // =========================

  yAngle = map(a.acceleration.y * 10,
               -100, 100,
               0, 180);

  yAngle = constrain(yAngle, 0, 180);

  // =========================
  // MOVE SERVOS
  // =========================

  servoZ.write(zAngle);
  servoY.write(yAngle);

  // Serial Monitor
  Serial.print("Z: ");
  Serial.print(zAngle);

  Serial.print("  Y: ");
  Serial.println(yAngle);

  delay(15);
}