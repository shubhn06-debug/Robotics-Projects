WAREHOUSE PERIMETER RADAR — ESP32 STANDALONE AP EDITION
========================================================

INCLUDED FILES
--------------
- warehouse_radar/warehouse_radar.ino   (Main firmware + High-DPI Web Dashboard)
- warehouse_radar/config.h              (Pinout, AP Wi-Fi, HW-870 & Servo config)

REQUIRED ARDUINO LIBRARIES (Tools > Manage Libraries)
-----------------------------------------------------
1. ESP32Servo (by Kevin Harrington / madhephaestus)
2. ArduinoJson (v6.x by Benoit Blanchon)
3. Adafruit GFX Library
4. Adafruit SH110X

BOARD SETTING
-------------
Tools > Board > ESP32 Arduino > "ESP32 Dev Module"

WIRING SUMMARY
--------------
- 1.3" SH1106 OLED (I2C) : SDA -> GPIO 21 | SCL -> GPIO 22 | VCC -> 3.3V | GND -> GND
- Front HC-SR04          : TRIG -> GPIO 5 | ECHO -> GPIO 18 (5V->3.3V divider) | VCC -> 5V
- Left HW-870            : OUT/AO -> GPIO 34 | VCC -> 3.3V | GND -> GND
- Right HW-870           : OUT/AO -> GPIO 35 | VCC -> 3.3V | GND -> GND
- Back HW-870            : OUT/AO -> GPIO 36 (VP) | VCC -> 3.3V | GND -> GND
- IR1 (Entry / Alarm)    : OUT -> GPIO 32 | VCC -> 3.3V | GND -> GND
- IR2 (Exit / Alarm)     : OUT -> GPIO 33 | VCC -> 3.3V | GND -> GND
- Active Buzzer          : (+) -> GPIO 25 | (-) -> GND
- Touch Sensor (TTP223)  : SIG -> GPIO 26 | VCC -> 3.3V | GND -> GND
- Turret Servo           : Signal -> GPIO 13 | VCC -> External 5V | GND -> Common GND

HOW TO CONNECT
--------------
1. Unzip this folder and open `warehouse_radar/warehouse_radar.ino` in Arduino IDE.
2. Upload to your ESP32.
3. Connect your phone/laptop to Wi-Fi:
      SSID:     WarehouseRadar
      Password: REPLACE_WITH_YOUR_OWN_PASSWORD
4. Open a browser and go to:
      http://192.168.4.1
