#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ==========================================
//   ESP8266 3D DASHBOARD (FINAL MASTER FIX)
// ==========================================

const char* ssid = "RoboRover_AP";
const char* password = "REPLACE_WITH_YOUR_OWN_PASSWORD"; // Set locally before flashing; do not commit your private password. 

ESP8266WebServer server(80);

// Global State Variables
int distC = 0, distL = 0, distR = 0;
String currentMode = "auto";  
String currentAction = "S";   
unsigned long lastSensorRead = 0;

// --- MOTOR PINS (L298N to ESP8266) ---
const int IN1 = 5;  // NodeMCU D1 
const int IN2 = 4;  // NodeMCU D2 
const int IN3 = 0;  // NodeMCU D3 
const int IN4 = 2;  // NodeMCU D4 

// --- ULTRASONIC SENSOR PINS ---
const int trigCenter = 14; // NodeMCU D5
const int echoCenter = 12; // NodeMCU D6
const int trigLeft = 13;   // NodeMCU D7
const int echoLeft = 15;   // NodeMCU D8
const int trigRight = 16;  // NodeMCU D0
const int echoRight = 3;   // NodeMCU RX

// --- ROBOT SETTINGS (Your Exact Config) ---
const int followDistMax = 25;    
const int stopDist = 15;         
const int burstTime = 80;        
const int turnBurstTime = 120;   

// ==========================================
//   HTML/CSS/JS (Glassmorphic + 3D CSS)
// ==========================================
const char MAIN_page[] PROGMEM = R"=====(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
  <title>Rover Command Center</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background: linear-gradient(135deg, #0f2027, #203a43, #2c5364); color: white; margin: 0; padding: 10px; height: 100vh; display: flex; flex-direction: column; align-items: center; overflow: hidden; user-select: none; -webkit-user-select: none; }
    .glass { background: rgba(255, 255, 255, 0.05); backdrop-filter: blur(10px); -webkit-backdrop-filter: blur(10px); border: 1px solid rgba(255, 255, 255, 0.1); border-radius: 15px; box-shadow: 0 4px 30px rgba(0, 0, 0, 0.5); padding: 15px; width: 90%; max-width: 400px; margin-bottom: 10px; text-align: center; }
    
    .scene { width: 120px; height: 120px; perspective: 600px; margin: 10px auto; }
    .rover { width: 100%; height: 100%; position: relative; transform-style: preserve-3d; transform: rotateX(60deg) rotateZ(0deg); transition: transform 0.2s cubic-bezier(0.175, 0.885, 0.32, 1.275); }
    .chassis { position: absolute; top: 15%; left: 25%; width: 50%; height: 70%; background: rgba(0, 255, 255, 0.1); border: 2px solid #0ff; box-shadow: 0 0 15px #0ff, inset 0 0 15px #0ff; border-radius: 8px; transform: translateZ(20px); }
    .wheel { position: absolute; width: 15%; height: 30%; background: rgba(255, 255, 255, 0.1); border: 2px solid #aaa; border-radius: 4px; }
    .w-fl { top: 15%; left: 5%; } .w-fr { top: 15%; right: 5%; }
    .w-bl { bottom: 15%; left: 5%; } .w-br { bottom: 15%; right: 5%; }
    .beam { position: absolute; width: 4px; height: 30px; background: rgba(255,0,255,0.8); top: -20px; left: 48%; box-shadow: 0 0 10px #f0f; border-radius: 50%; opacity: 0; transition: opacity 0.1s; }
    
    .sensors { display: flex; justify-content: space-between; font-weight: bold; margin-bottom: 5px; }
    .sensor-val { color: #0ff; text-shadow: 0 0 5px #0ff; font-size: 1.2rem; }
    
    .toggle-btn { background: rgba(0, 255, 255, 0.2); border: 1px solid #0ff; color: #fff; padding: 10px 20px; border-radius: 20px; font-weight: bold; cursor: pointer; text-transform: uppercase; letter-spacing: 2px; box-shadow: 0 0 10px rgba(0,255,255,0.3); margin-bottom: 10px; width: 100%;}
    .brake-btn { background: rgba(255, 0, 0, 0.2); border: 2px solid #ff4444; color: white; padding: 15px; border-radius: 10px; width: 100%; font-size: 1.2rem; font-weight: bold; cursor: pointer; text-shadow: 0 0 5px #f00; box-shadow: 0 0 15px rgba(255,0,0,0.4); text-transform: uppercase; letter-spacing: 2px; transition: 0.1s;}
    .brake-btn:active { background: rgba(255,0,0,0.6); }
    
    .controls { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; margin-top: 10px; opacity: 0.3; pointer-events: none; transition: opacity 0.2s; }
    .controls.active { opacity: 1; pointer-events: auto; }
    .btn { background: rgba(255,255,255,0.1); border: 1px solid rgba(255,255,255,0.3); color: white; padding: 15px 0; border-radius: 12px; font-size: 1.5rem; cursor: pointer; display: flex; justify-content: center; align-items: center; }
    .btn:active { background: rgba(0, 255, 255, 0.5); box-shadow: 0 0 15px #0ff; }
    .empty { background: transparent; border: none; }
  </style>
</head>
<body>

  <div class="glass">
    <div class="scene">
      <div class="rover" id="rover3d">
        <div class="w-fl wheel"></div><div class="w-fr wheel"></div>
        <div class="w-bl wheel"></div><div class="w-br wheel"></div>
        <div class="chassis"><div class="beam" id="beam"></div></div>
      </div>
    </div>
    <div class="sensors">
      <div>L: <span class="sensor-val" id="valL">--</span></div>
      <div>C: <span class="sensor-val" id="valC">--</span></div>
      <div>R: <span class="sensor-val" id="valR">--</span></div>
    </div>
  </div>

  <div class="glass">
    <button class="brake-btn" onclick="brake()" ontouchstart="brake(); event.preventDefault();">EMERGENCY BRAKE</button>
    <button class="toggle-btn" id="modeBtn" onclick="toggleMode()">MODE: AUTO</button>
    
    <div class="controls" id="dpad">
      <div class="empty"></div>
      <div class="btn" onmousedown="snd('F')" onmouseup="snd('S')" ontouchstart="snd('F'); event.preventDefault();" ontouchend="snd('S'); event.preventDefault();">▲</div>
      <div class="empty"></div>
      <div class="btn" onmousedown="snd('L')" onmouseup="snd('S')" ontouchstart="snd('L'); event.preventDefault();" ontouchend="snd('S'); event.preventDefault();">◀️</div>
      <div class="btn" onmousedown="snd('B')" onmouseup="snd('S')" ontouchstart="snd('B'); event.preventDefault();" ontouchend="snd('S'); event.preventDefault();">▼</div>
      <div class="btn" onmousedown="snd('R')" onmouseup="snd('S')" ontouchstart="snd('R'); event.preventDefault();" ontouchend="snd('S'); event.preventDefault();">▶️</div>
    </div>
  </div>

  <script>
    let mode = 'auto';
    let currentCmd = 'S'; 

    function toggleMode() {
      mode = mode === 'auto' ? 'manual' : 'auto';
      currentCmd = 'S'; 
      document.getElementById('modeBtn').innerText = 'MODE: ' + mode.toUpperCase();
      document.getElementById('dpad').className = mode === 'manual' ? 'controls active' : 'controls';
      fetch('/setMode?m=' + mode);
    }

    function brake() {
      mode = 'manual';
      currentCmd = 'S';
      document.getElementById('modeBtn').innerText = 'MODE: MANUAL';
      document.getElementById('dpad').className = 'controls active';
      fetch('/brake');
    }

    function snd(action) {
      if(mode === 'manual' && action !== currentCmd) {
        currentCmd = action; 
        fetch('/setAct?a=' + action);
      }
    }

    function update3D(action, dist) {
      const r = document.getElementById('rover3d');
      const b = document.getElementById('beam');
      
      if(action==='F') r.style.transform = 'rotateX(45deg) rotateZ(0deg) translateY(-20px)';
      else if(action==='B') r.style.transform = 'rotateX(75deg) rotateZ(0deg) translateY(20px)';
      else if(action==='L') r.style.transform = 'rotateX(60deg) rotateZ(-35deg)';
      else if(action==='R') r.style.transform = 'rotateX(60deg) rotateZ(35deg)';
      else r.style.transform = 'rotateX(60deg) rotateZ(0deg)';

      if(dist > 0 && dist < 30) b.style.opacity = '1';
      else b.style.opacity = '0';
    }

    setInterval(() => {
      fetch('/data').then(res => res.json()).then(data => {
        document.getElementById('valL').innerText = data.l;
        document.getElementById('valC').innerText = data.c;
        document.getElementById('valR').innerText = data.r;
        update3D(data.act, data.c);
        
        if(data.m !== mode) {
          mode = data.m;
          document.getElementById('modeBtn').innerText = 'MODE: ' + mode.toUpperCase();
          document.getElementById('dpad').className = mode === 'manual' ? 'controls active' : 'controls';
        }
      });
    }, 250);
  </script>
</body>
</html>
)=====";


void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);

  server.on("/", []() {
    server.send(200, "text/html", MAIN_page);
  });

  server.on("/data", []() {
    String json = "{\"l\":" + String(distR) + 
                  ",\"c\":" + String(distC) + 
                  ",\"r\":" + String(distL) + 
                  ",\"m\":\"" + currentMode + "\"" +
                  ",\"act\":\"" + currentAction + "\"}";
    server.send(200, "application/json", json);
  });

  server.on("/setMode", []() {
    if (server.hasArg("m")) {
      currentMode = server.arg("m");
      currentAction = "S"; 
      stopMotors();
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/setAct", []() {
    if (server.hasArg("a") && currentMode == "manual") {
      currentAction = server.arg("a");
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/brake", []() {
    currentMode = "manual";
    currentAction = "S";
    stopMotors();
    server.send(200, "text/plain", "BRAKED");
  });

  server.begin();

  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(trigCenter, OUTPUT); pinMode(echoCenter, INPUT);
  pinMode(trigLeft, OUTPUT); pinMode(echoLeft, INPUT);
  pinMode(trigRight, OUTPUT); pinMode(echoRight, INPUT);

  stopMotors();
}


void loop() {
  server.handleClient(); 

  if (millis() - lastSensorRead >= 40) {
    distC = getFastDistance(trigCenter, echoCenter);
    distL = getFastDistance(trigLeft, echoLeft);    
    distR = getFastDistance(trigRight, echoRight);  
    lastSensorRead = millis();
  }

  // Dual-Brain Movement Logic
  if (currentMode == "auto") {
    // AUTO MODE
    if (distC > stopDist && distC <= followDistMax) {
      currentAction = "F"; autoForward();
    }
    else if (distC > 0 && distC <= stopDist) {
      currentAction = "S"; stopMotors();
    }
    else if (distL > stopDist && distL <= followDistMax) {
      currentAction = "R"; autoLeft(); 
    }
    else if (distR > stopDist && distR <= followDistMax) {
      currentAction = "L"; autoRight(); 
    }
    else {
      currentAction = "S"; stopMotors();
    }
  } 
  else {
    // MANUAL MODE
    if (currentAction == "F") manForward();
    else if (currentAction == "B") manBackward();
    else if (currentAction == "L") manLeft();
    else if (currentAction == "R") manRight();
    else stopMotors();
  }
}

// --- HIGH SPEED ULTRASONIC FUNCTION ---
int getFastDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 15000); 
  if (duration == 0) return 999; 
  return duration * 0.034 / 2;
}

// =======================================
//   MANUAL MODE (FLIPPED PHYSICAL DIRECTIONS)
// =======================================
// ALL manual directions inverted so the physical robot perfectly matches your UI buttons
void manForward() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); 
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); 
}
void manBackward() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); 
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); 
}
void manLeft() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);  
}
void manRight() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);  
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
}

// =======================================
//   AUTO MODE (BURST / STEP MOVEMENT)
// =======================================
// Forward is fixed. Left and Right kept exactly as they were before.
void autoForward() {
  manForward(); delay(burstTime); stopMotors(); delay(100);     
}
void autoLeft() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);  
  delay(turnBurstTime); stopMotors(); delay(100);         
}
void autoRight() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);  
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  delay(turnBurstTime); stopMotors(); delay(100);       
}

void stopMotors() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}