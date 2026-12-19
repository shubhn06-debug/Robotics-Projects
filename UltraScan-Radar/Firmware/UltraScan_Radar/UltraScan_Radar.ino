/*
 =====================================================
        PREMIUM ULTRASONIC RADAR SYSTEM
 =====================================================

 Components:
 - Arduino UNO
 - HC-SR04 Ultrasonic Sensor
 - SG90 Servo
 - 1.3" OLED Display (I2C)
 - Buzzer
 - Red Yellow Green Signal LEDs

 Library Required:
 - U8g2

 Install:
 Arduino IDE -> Library Manager
 Search -> U8g2

 =====================================================
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Servo.h>

// =====================================================
// OLED DISPLAY
// =====================================================
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// =====================================================
// SERVO
// =====================================================
Servo radarServo;

// =====================================================
// PINS
// =====================================================
#define TRIG_PIN   9
#define ECHO_PIN   10

#define SERVO_PIN  6

#define BUZZER     3

#define RED_LED    4
#define YELLOW_LED 5
#define GREEN_LED  7

// =====================================================
// VARIABLES
// =====================================================
int angle = 0;
bool directionForward = true;

long duration;
int distance;

// =====================================================
// SETUP
// =====================================================
void setup() {

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(BUZZER, OUTPUT);

  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  radarServo.attach(SERVO_PIN);

  u8g2.begin();

  startupAnimation();
}

// =====================================================
// LOOP
// =====================================================
void loop() {

  // Servo Sweep
  radarServo.write(angle);

  // Read Distance
  distance = getDistance();

  // LED Logic
  updateSignals(distance);

  // Buzzer Logic
  updateBuzzer(distance);

  // Draw Radar UI
  drawRadar(distance, angle);

  // Sweep Logic
  if (directionForward) {
    angle += 2;
    if (angle >= 180) {
      directionForward = false;
    }
  }
  else {
    angle -= 2;
    if (angle <= 0) {
      directionForward = true;
    }
  }

  delay(25);
}

// =====================================================
// DISTANCE FUNCTION
// =====================================================
int getDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, 25000);

  int dist = duration * 0.034 / 2;

  if (dist <= 0 || dist > 200) {
    dist = 200;
  }

  return dist;
}

// =====================================================
// SIGNAL LIGHT CONTROL
// =====================================================
void updateSignals(int d) {

  digitalWrite(RED_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(GREEN_LED, LOW);

  if (d < 15) {
    digitalWrite(RED_LED, HIGH);
  }
  else if (d < 40) {
    digitalWrite(YELLOW_LED, HIGH);
  }
  else {
    digitalWrite(GREEN_LED, HIGH);
  }
}

// =====================================================
// BUZZER CONTROL
// =====================================================
void updateBuzzer(int d) {

  if (d < 15) {

    tone(BUZZER, 2000);
    delay(40);
    noTone(BUZZER);
    delay(40);

  }
  else if (d < 40) {

    tone(BUZZER, 1200);
    delay(100);
    noTone(BUZZER);
    delay(100);

  }
  else {

    noTone(BUZZER);
  }
}

// =====================================================
// RADAR DISPLAY
// =====================================================
void drawRadar(int d, int a) {

  u8g2.clearBuffer();

  // Border
  u8g2.drawFrame(0, 0, 128, 64);

  // Title
  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(4, 8, "ULTRASONIC RADAR");

  // Radar Circle
  u8g2.drawCircle(64, 60, 45);
  u8g2.drawCircle(64, 60, 30);
  u8g2.drawCircle(64, 60, 15);

  // Radar Sweep Line
  float rad = radians(a);

  int x2 = 64 + cos(rad) * 45;
  int y2 = 60 - sin(rad) * 45;

  u8g2.drawLine(64, 60, x2, y2);

  // Object Detection Dot
  if (d < 80) {

    int objX = 64 + cos(rad) * map(d, 0, 80, 5, 45);
    int objY = 60 - sin(rad) * map(d, 0, 80, 5, 45);

    u8g2.drawDisc(objX, objY, 3);
  }

  // Distance Text
  char distText[20];
  sprintf(distText, "DIST: %d cm", d);
  u8g2.drawStr(2, 18, distText);

  // Status Text
  if (d < 15) {
    u8g2.drawStr(90, 18, "DANGER");
  }
  else if (d < 40) {
    u8g2.drawStr(90, 18, "WARN");
  }
  else {
    u8g2.drawStr(95, 18, "SAFE");
  }

  // Signal Bars
  for (int i = 0; i < 5; i++) {

    int barHeight = (i + 1) * 4;

    if (d < (80 - i * 15)) {
      u8g2.drawBox(115 + i * 2, 63 - barHeight, 2, barHeight);
    }
  }

  u8g2.sendBuffer();
}

// =====================================================
// STARTUP ANIMATION
// =====================================================
void startupAnimation() {

  for (int i = 0; i < 128; i += 4) {

    u8g2.clearBuffer();

    u8g2.setFont(u8g2_font_6x12_tf);

    u8g2.drawStr(20, 25, "INITIALIZING");
    u8g2.drawFrame(10, 40, 108, 10);
    u8g2.drawBox(12, 42, i - 4, 6);

    u8g2.sendBuffer();

    tone(BUZZER, 1000 + i * 5, 20);

    delay(40);
  }

  noTone(BUZZER);
}