// ============================================================================
// WAREHOUSE PERIMETER RADAR — ESP32 FIRMWARE (STANDALONE AP + SH1106 + HW-870)
// ----------------------------------------------------------------------------
// Non-blocking servo sweep + Front HC-SR04 ultrasonic + 3x HW-870 proximity
// + 2x IR intrusion/occupancy + 1.3" SH1106 OLED + touch arm/disarm
// + local ESP32 Wi-Fi web dashboard.
//
// Board: Tools > Board > ESP32 Arduino > "ESP32 Dev Module"
//
// Libraries (Arduino IDE > Tools > Manage Libraries):
//   - ESP32Servo (Kevin Harrington / madhephaestus)
//   - ArduinoJson (Benoit Blanchon) v6.x
//   - Adafruit GFX Library
//   - Adafruit SH110X
//   (WiFi, WebServer, Wire ship with the ESP32 core.)
//
// CRITICAL SAFETY RULE (do not weaken this):
//   The buzzer is driven from EXACTLY ONE function: enforceIrOnlyBuzzer().
//   It reads ONLY ir1Breached/ir2Breached. Ultrasonic and HW-870 data must
//   never reach that function, directly or indirectly.
// ============================================================================

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#include "config.h"

// Default Access Point credentials (can also be overridden in config.h)
#ifndef AP_SSID
#define AP_SSID "WarehouseRadar"
#endif
#ifndef AP_PASSWORD
#define AP_PASSWORD "REPLACE_WITH_YOUR_OWN_PASSWORD" // Must be at least 8 characters
#endif

// ---------------------------------------------------------------------------
// Globals
// ---------------------------------------------------------------------------
Servo turretServo;
Adafruit_SH1106G oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
WebServer server(80);

// Sweep state (non-blocking)
int servoAngle = SWEEP_MIN_DEG;
int servoDir = 1;                 // +1 sweeping up, -1 sweeping down
unsigned long lastStepMs = 0;

// Latest sensor readings (updated once per sweep step)
// [0] = Front HC-SR04, [1] = Left HW-870, [2] = Right HW-870, [3] = Back HW-870
float distanceCm[4] = {0, 0, 0, 0};
float sensorAbsAngle[4] = {0, 0, 0, 0};

// IR state
bool ir1Breached = false;
bool ir2Breached = false;
bool alarmActive = false;
unsigned long buzzerPulseStart = 0;
bool buzzerPulseOn = false;

// Occupancy counting (same IR1/IR2 wiring, dual-role — see updateOccupancy())
int lastIr1EdgeState = HIGH;
int lastIr2EdgeState = HIGH;
unsigned long lastEntryEventMs = 0;
unsigned long lastExitEventMs = 0;
int peopleInside = 0;
unsigned long totalEntered = 0;
unsigned long totalExited = 0;

// Touch / arm-disarm
bool systemArmed = true;
bool lastTouchState = false;
unsigned long lastTouchChangeMs = 0;
const unsigned long TOUCH_DEBOUNCE_MS = 250;

// Edge Impulse (advisory only, never wired to the buzzer)
bool aiAnomalyFlag = false;
float aiAnomalyScore = 0.0f;

// Local alert log ring buffer
struct AlertEntry {
  unsigned long uptimeSec;
  char source[16];
  char message[48];
};
const uint8_t MAX_ALERTS = 8;
AlertEntry alertLog[MAX_ALERTS];
uint8_t alertCount = 0;
uint8_t alertHead = 0;

// ---------------------------------------------------------------------------
// Embedded Offline-Ready Web Dashboard — High-DPI Exact Match
// ---------------------------------------------------------------------------
const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>PERIMETER RADAR</title>
<style>
  :root {
    --bg: #050709;
    --card: #0a0d10;
    --card-2: #0d1115;
    --border: #151c20;
    --border-hi: #212c33;
    --text: #e6eef2;
    --sub: #8b9ca6;
    --muted: #556670;
    --green: #10f578;
    --cyan: #38bdf8;
    --amber: #f59e0b;
    --red: #ff3b4e;
    --gold: #d4a843;
    --mono: ui-monospace, SFMono-Regular, "SF Mono", Menlo, Consolas, monospace;
    --sans: -apple-system, BlinkMacSystemFont, "Inter", "Segoe UI", Roboto, sans-serif;
  }

  * { box-sizing: border-box; margin: 0; padding: 0; }
  html, body {
    height: 100%; background: var(--bg); color: var(--text);
    font-family: var(--mono); -webkit-font-smoothing: antialiased;
  }

  /* ==================== COMMAND CENTER ==================== */
  #cmdView {
    display: flex; flex-direction: column; min-height: 100vh;
    background: radial-gradient(circle at 50% 54%, rgba(16, 245, 120, 0.045) 0%, var(--bg) 52%);
  }

  .topbar {
    display: flex; justify-content: space-between; align-items: center; gap: 12px;
    padding: 13px 22px; border-bottom: 1px solid var(--border);
    background: rgba(5, 7, 9, 0.94);
  }
  .brand-title {
    color: var(--green); font-size: 1rem; font-weight: 700; letter-spacing: 2.6px;
    text-shadow: 0 0 14px rgba(16, 245, 120, 0.25);
  }
  .brand-sub { font-size: 0.68rem; color: var(--muted); margin-top: 3px; letter-spacing: 0.3px; }

  .top-right { display: flex; align-items: center; gap: 14px; }
  .clock-box { text-align: right; font-size: 0.68rem; line-height: 1.45; color: var(--muted); }
  .clock-box .date { color: var(--sub); }

  .nav-btn {
    background: transparent; color: #b6c6cf; border: 1px solid var(--border-hi);
    padding: 6px 12px; border-radius: 5px; font-family: var(--mono); font-size: 0.7rem;
    cursor: pointer; transition: border-color 0.15s, color 0.15s, background 0.15s;
  }
  .nav-btn:hover { border-color: #364954; color: #fff; background: rgba(255,255,255,0.03); }

  #alarmStrip {
    display: none; background: rgba(255, 59, 78, 0.14); border-bottom: 1px solid rgba(255, 59, 78, 0.55);
    color: #ffd5da; text-align: center; padding: 7px; font-size: 0.72rem; font-weight: 700;
    letter-spacing: 2px; animation: alarmPulse 0.8s infinite alternate;
  }
  @keyframes alarmPulse { from { opacity: 0.65; } to { opacity: 1; } }

  /* 3-Column Exact Layout */
  .main-grid {
    flex: 1; display: grid; grid-template-columns: 288px 1fr 292px;
    gap: 18px; padding: 18px 22px; align-items: stretch;
  }
  @media (max-width: 1060px) { .main-grid { grid-template-columns: 1fr; } }

  .col-left { display: flex; flex-direction: column; gap: 16px; }

  .card {
    background: var(--card); border: 1px solid var(--border);
    border-radius: 6px; padding: 16px;
  }
  .card-hdr {
    display: flex; justify-content: space-between; align-items: center;
    font-size: 0.66rem; letter-spacing: 1.6px; color: var(--muted);
    text-transform: uppercase; margin-bottom: 14px;
  }
  .live-badge {
    display: inline-flex; align-items: center; gap: 6px;
    color: var(--green); font-size: 0.66rem; font-weight: 700; letter-spacing: 1.4px;
  }
  .live-dot {
    width: 6px; height: 6px; border-radius: 50%; background: var(--green);
    box-shadow: 0 0 8px var(--green); animation: blinkDot 1.6s infinite;
  }
  .live-badge.offline { color: var(--red); }
  .live-badge.offline .live-dot { background: var(--red); box-shadow: 0 0 8px var(--red); }
  @keyframes blinkDot { 0%,100% { opacity: 1; } 50% { opacity: 0.3; } }

  /* Armed / Disarmed Hero Row */
  .arm-row {
    display: flex; align-items: center; gap: 12px; padding-bottom: 14px;
    border-bottom: 1px solid var(--border); cursor: pointer; user-select: none;
  }
  .arm-icon {
    width: 36px; height: 36px; border-radius: 50%; display: grid; place-items: center;
    flex-shrink: 0; transition: all 0.2s ease;
    border: 1px solid rgba(16, 245, 120, 0.35); background: rgba(16, 245, 120, 0.08); color: var(--green);
  }
  .arm-icon.disarmed {
    border-color: rgba(255, 59, 78, 0.38); background: rgba(255, 59, 78, 0.08); color: var(--red);
  }
  .arm-title { font-family: var(--sans); font-size: 0.96rem; font-weight: 700; color: var(--text); }
  .arm-sub { font-size: 0.66rem; color: var(--muted); margin-top: 2px; }

  .kv-grid {
    display: grid; grid-template-columns: 1fr 1fr; gap: 13px 10px;
    padding: 13px 0; border-bottom: 1px solid var(--border);
  }
  .kv-lbl { font-size: 0.65rem; color: var(--muted); margin-bottom: 3px; }
  .kv-val { font-size: 0.86rem; font-weight: 700; color: var(--text); }

  .sec-row { padding: 12px 0; border-bottom: 1px solid var(--border); }
  .sec-row:last-child { border-bottom: none; padding-bottom: 0; }
  .occ-flex { display: flex; justify-content: space-between; align-items: baseline; margin-top: 4px; }
  .occ-io { font-size: 0.68rem; color: var(--muted); }

  /* Ultrasonic + HW-870 Mapping Card */
  .ultra-title {
    font-size: 0.64rem; line-height: 1.5; letter-spacing: 1.3px;
    color: var(--muted); text-transform: uppercase; margin-bottom: 14px;
  }
  .u-item { margin-bottom: 12px; }
  .u-item:last-child { margin-bottom: 0; }
  .u-top { display: flex; justify-content: space-between; font-size: 0.72rem; margin-bottom: 5px; }
  .u-name { color: #b4c4cd; }
  .u-cm { font-weight: 700; color: var(--text); }
  .u-track { height: 4px; background: #141c21; border-radius: 2px; overflow: hidden; }
  .u-fill { height: 100%; width: 0%; border-radius: 2px; transition: width 0.2s ease; }

  /* Center Radar Stage */
  .radar-stage {
    display: flex; align-items: center; justify-content: center;
    min-height: 460px; position: relative;
  }
  #radarWrap { width: 100%; max-width: 560px; aspect-ratio: 1 / 1; position: relative; }
  canvas#radar { width: 100%; height: 100%; display: block; }

  /* Right Event Log */
  .log-card { display: flex; flex-direction: column; max-height: calc(100vh - 102px); }
  .log-list {
    flex: 1; overflow-y: auto; display: flex; flex-direction: column; gap: 9px; padding-right: 3px;
  }
  .log-list::-webkit-scrollbar { width: 4px; }
  .log-list::-webkit-scrollbar-thumb { background: #1b262c; border-radius: 4px; }

  .log-entry {
    background: var(--card-2); border: 1px solid var(--border);
    border-radius: 5px; padding: 10px 12px;
  }
  .log-entry.breach { border-color: rgba(255, 59, 78, 0.28); background: rgba(255, 59, 78, 0.035); }
  .log-hdr { display: flex; justify-content: space-between; font-size: 0.66rem; margin-bottom: 4px; }
  .log-src { font-weight: 700; letter-spacing: 0.8px; color: var(--green); }
  .log-entry.breach .log-src { color: var(--red); }
  .log-time { color: var(--muted); }
  .log-msg { font-family: var(--sans); font-size: 0.78rem; color: #dbe6ec; }
  .ack-btn {
    margin-top: 8px; background: transparent; border: 1px solid #222f37; color: #8b9da7;
    font-family: var(--mono); font-size: 0.62rem; letter-spacing: 1.2px;
    padding: 4px 8px; border-radius: 3px; cursor: pointer;
  }
  .ack-btn:hover { border-color: var(--red); color: #fff; }
  .ack-btn.done { border-color: #172b20; color: var(--green); cursor: default; }

  /* ==================== SITE HERO VIEW ==================== */
  #siteView {
    display: none; min-height: 100vh; position: relative; overflow: hidden;
    background: #040709; font-family: var(--sans);
  }
  canvas#heroCanvas { position: absolute; inset: 0; width: 100%; height: 100%; pointer-events: none; z-index: 0; }
  .site-wrap {
    position: relative; z-index: 2; max-width: 1220px; margin: 0 auto; padding: 0 28px;
    min-height: 100vh; display: flex; flex-direction: column;
  }
  .site-nav { display: flex; justify-content: space-between; align-items: center; padding: 24px 0; }
  .site-brand { display: flex; align-items: center; gap: 10px; font-family: var(--mono); font-weight: 800; font-size: 0.88rem; letter-spacing: 1.4px; }
  .brand-sq { width: 20px; height: 20px; border-radius: 4px; background: var(--green); box-shadow: 0 0 12px rgba(16,245,120,0.45); }
  .site-links { display: flex; gap: 28px; color: #879aa4; font-size: 0.84rem; }
  @media (max-width: 780px) { .site-links { display: none; } }

  .hero-grid {
    flex: 1; display: grid; grid-template-columns: 1.15fr 0.85fr; align-items: center; gap: 24px; padding: 20px 0 40px;
  }
  @media (max-width: 900px) { .hero-grid { grid-template-columns: 1fr; } }

  .hero-h1 { font-size: clamp(2.5rem, 5.2vw, 4.2rem); font-weight: 800; line-height: 1.05; letter-spacing: -1.8px; color: #f2f7fa; }
  .hero-h1 span { color: var(--gold); }
  .hero-p { margin-top: 20px; max-width: 490px; color: #8c9fa9; font-size: 0.96rem; line-height: 1.6; }
  .hero-cta { display: flex; align-items: center; gap: 20px; margin-top: 28px; flex-wrap: wrap; }
  .cta-green {
    background: var(--green); color: #031409; border: none; padding: 12px 22px;
    border-radius: 6px; font-weight: 700; font-size: 0.88rem; cursor: pointer;
    box-shadow: 0 0 24px rgba(16, 245, 120, 0.32); transition: transform 0.15s;
  }
  .cta-green:hover { transform: translateY(-1px); }
  .cta-ghost { color: #b8c9d2; font-size: 0.86rem; cursor: pointer; text-decoration: none; border-bottom: 1px solid #26353d; padding-bottom: 2px; }

  .hero-strip {
    display: flex; gap: 32px; flex-wrap: wrap; margin-top: 44px; padding-top: 20px;
    border-top: 1px solid rgba(255,255,255,0.07); font-family: var(--mono);
  }
  .hs-lbl { font-size: 0.62rem; color: var(--muted); letter-spacing: 1.2px; }
  .hs-val { font-size: 0.92rem; font-weight: 700; margin-top: 4px; color: #e8f3f8; }

  .float-col { display: flex; flex-direction: column; align-items: flex-end; gap: 110px; }
  .f-pill {
    background: rgba(9, 14, 17, 0.84); border: 1px solid #1b282e; border-radius: 6px;
    padding: 11px 16px; min-width: 148px; backdrop-filter: blur(8px); font-family: var(--mono);
  }
  .f-pill .hs-val { font-size: 1rem; }
</style>
</head>
<body>

<!-- ==================== COMMAND CENTER ==================== -->
<div id="cmdView">
  <header class="topbar">
    <div>
      <div class="brand-title">PERIMETER RADAR</div>
      <div class="brand-sub">warehouse-radar-01 &middot; autonomous perimeter surveillance</div>
    </div>
    <div class="top-right">
      <div class="clock-box">
        <div class="date" id="hdrDate">--</div>
        <div>esp32-ap@192.168.4.1</div>
      </div>
      <button class="nav-btn" onclick="showView('site')">Site</button>
      <button id="topArmBtn" class="nav-btn" onclick="toggleArm()">Disarm</button>
    </div>
  </header>

  <div id="alarmStrip">&#9888; IR PERIMETER BREACH DETECTED &mdash; ALARM ACTIVE &#9888;</div>

  <main class="main-grid">
    <!-- LEFT COLUMN -->
    <div class="col-left">
      <section class="card">
        <div class="card-hdr">
          <span>System Status</span>
          <span id="liveBadge" class="live-badge"><span class="live-dot"></span><span id="liveTxt">LIVE</span></span>
        </div>

        <div class="arm-row" onclick="toggleArm()" title="Click to toggle Armed / Disarmed">
          <div id="armIcon" class="arm-icon"></div>
          <div>
            <div id="armTitle" class="arm-title">System Armed</div>
            <div class="arm-sub">Touch override &middot; local</div>
          </div>
        </div>

        <div class="kv-grid">
          <div><div class="kv-lbl">Servo Angle</div><div class="kv-val" id="mAngle">0&deg;</div></div>
          <div><div class="kv-lbl">AP Clients</div><div class="kv-val" id="mClients">1</div></div>
          <div><div class="kv-lbl">Firmware</div><div class="kv-val">1.0.0</div></div>
          <div><div class="kv-lbl">Uptime</div><div class="kv-val" id="mUptime">0h 0m 0s</div></div>
        </div>

        <div class="sec-row">
          <div class="kv-lbl">AI Spatial Anomaly</div>
          <div class="kv-val" id="mAi">Nominal</div>
        </div>

        <div class="sec-row">
          <div class="kv-lbl">Room Occupancy (same IR1/IR2)</div>
          <div class="occ-flex">
            <span class="kv-val"><span id="occInside">0</span> Inside</span>
            <span class="occ-io">IN <span id="occIn">0</span> &middot; OUT <span id="occOut">0</span></span>
          </div>
        </div>
      </section>

      <section class="card">
        <div class="ultra-title">Spatial Mapping<br>(Display Only &mdash; Never Drives The Alarm)</div>

        <div class="u-item">
          <div class="u-top"><span class="u-name">Front (Ultrasonic)</span><span class="u-cm" id="d1Txt">0 cm</span></div>
          <div class="u-track"><div id="b1" class="u-fill" style="background:var(--cyan)"></div></div>
        </div>
        <div class="u-item">
          <div class="u-top"><span class="u-name">Left (HW-870)</span><span class="u-cm" id="d2Txt">0 cm</span></div>
          <div class="u-track"><div id="b2" class="u-fill" style="background:var(--amber)"></div></div>
        </div>
        <div class="u-item">
          <div class="u-top"><span class="u-name">Right (HW-870)</span><span class="u-cm" id="d3Txt">0 cm</span></div>
          <div class="u-track"><div id="b3" class="u-fill" style="background:var(--red)"></div></div>
        </div>
        <div class="u-item">
          <div class="u-top"><span class="u-name">Back (HW-870)</span><span class="u-cm" id="d4Txt">0 cm</span></div>
          <div class="u-track"><div id="b4" class="u-fill" style="background:var(--green)"></div></div>
        </div>
      </section>
    </div>

    <!-- CENTER RADAR -->
    <section class="radar-stage">
      <div id="radarWrap"><canvas id="radar"></canvas></div>
    </section>

    <!-- RIGHT EVENT LOG -->
    <section class="card log-card">
      <div class="card-hdr"><span>Event Log</span></div>
      <div id="eventLog" class="log-list">
        <div class="log-entry">
          <div class="log-hdr"><span class="log-src">SYSTEM</span><span class="log-time">boot</span></div>
          <div class="log-msg">Armed via local boot</div>
        </div>
      </div>
    </section>
  </main>
</div>

<!-- ==================== SITE HERO VIEW ==================== -->
<div id="siteView">
  <canvas id="heroCanvas"></canvas>
  <div class="site-wrap">
    <nav class="site-nav">
      <div class="site-brand"><span class="brand-sq"></span>PERIMETER<span style="color:var(--green)">RADAR</span></div>
      <div class="site-links">
        <span>Features</span><span>Hardware</span><span>How it works</span><span>Applications</span>
      </div>
      <button class="nav-btn" onclick="showView('cmd')">Command Center</button>
    </nav>

    <div class="hero-grid">
      <div>
        <h1 class="hero-h1">The blind spot<br><span>ends here.</span></h1>
        <p class="hero-p">One servo sweeps the full front face, three fixed sensors watch the rest &mdash; an alarm that only IR confirmation can trigger, and a live feed to a command center that never blinks.</p>
        <div class="hero-cta">
          <button class="cta-green" onclick="showView('cmd')">Enter Command Center &rarr;</button>
          <a class="cta-ghost" onclick="showView('cmd')">Watch the sweep &darr;</a>
        </div>
        <div class="hero-strip">
          <div><div class="hs-lbl">SERVO</div><div class="hs-val" id="hsServo">000&deg;</div></div>
          <div><div class="hs-lbl">CLEARANCE</div><div class="hs-val" id="hsClear">0cm</div></div>
          <div><div class="hs-lbl">IR ALARM</div><div class="hs-val" id="hsAlarm" style="color:var(--green)">CLEAR</div></div>
          <div><div class="hs-lbl">LINK</div><div class="hs-val">ESP32 AP</div></div>
        </div>
      </div>

      <div class="float-col">
        <div class="f-pill"><div class="hs-lbl">ULTRASONIC</div><div class="hs-val" id="fcDist">0 cm</div></div>
        <div class="f-pill"><div class="hs-lbl">IR SENSORS</div><div class="hs-val" id="fcArm" style="color:var(--green)">ARMED</div></div>
      </div>
    </div>
  </div>
</div>

<script>
const MAX_CM = 200; // Set to 400 if ULTRASONIC_MAX_CM in config.h is 400
const BEAMS = [
  { rgb: '56, 189, 248', hex: '#38bdf8' }, // Front
  { rgb: '245, 158, 11', hex: '#f59e0b' }, // Left
  { rgb: '255, 59, 78',  hex: '#ff3b4e' }, // Right
  { rgb: '16, 245, 120', hex: '#10f578' }  // Back
];

const SVG_ARMED = `<svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round"><path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"/></svg>`;
const SVG_DISARMED = `<svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round"><path d="M19.69 14a6.9 6.9 0 0 0 .31-2V5l-8-3-3.16 1.18"/><path d="M4.73 4.73L4 5v7c0 6 8 10 8 10a20.29 20.29 0 0 0 5.62-4.38"/><line x1="1" y1="1" x2="23" y2="23"/></svg>`;

const radarWrap = document.getElementById('radarWrap');
const radarCanvas = document.getElementById('radar');
const rctx = radarCanvas.getContext('2d');
const heroCanvas = document.getElementById('heroCanvas');
const hctx = heroCanvas.getContext('2d');

let activeView = 'cmd';
let rSize = 560;
let targetAngles = [0, 90, 180, 270];
let smoothAngles = [0, 90, 180, 270];
let targetDists  = [MAX_CM, MAX_CM, MAX_CM, MAX_CM];
let smoothDists  = [MAX_CM, MAX_CM, MAX_CM, MAX_CM];
const trail = [];
const ackSet = new Set();

function resizeCanvases() {
  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  rSize = radarWrap.clientWidth || 560;
  radarCanvas.width  = rSize * dpr;
  radarCanvas.height = rSize * dpr;
  rctx.setTransform(dpr, 0, 0, dpr, 0, 0);

  if (activeView === 'site') {
    heroCanvas.width  = window.innerWidth * dpr;
    heroCanvas.height = window.innerHeight * dpr;
    hctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  }
}
window.addEventListener('resize', resizeCanvases);
resizeCanvases();

function showView(v) {
  activeView = v;
  document.getElementById('cmdView').style.display  = v === 'cmd' ? 'flex' : 'none';
  document.getElementById('siteView').style.display = v === 'site' ? 'block' : 'none';
  resizeCanvases();
}

function updateDate() {
  document.getElementById('hdrDate').textContent = new Date().toLocaleDateString(undefined, {
    weekday: 'long', month: 'long', day: 'numeric', year: 'numeric'
  });
}
updateDate();

function fmtUptime(s) {
  const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), sec = s % 60;
  return `${h}h ${m}m ${sec}s`;
}

function lerpAngle(a, b, f) {
  let d = ((b - a + 540) % 360) - 180;
  return (a + d * f + 360) % 360;
}

function drawRadar() {
  if (activeView !== 'cmd') return;
  const cx = rSize / 2, cy = rSize / 2, R = rSize * 0.455;
  const now = performance.now();

  rctx.clearRect(0, 0, rSize, rSize);

  const amb = rctx.createRadialGradient(cx, cy, 2, cx, cy, R);
  amb.addColorStop(0, 'rgba(16, 245, 120, 0.06)');
  amb.addColorStop(1, 'rgba(5, 7, 9, 0)');
  rctx.fillStyle = amb;
  rctx.beginPath(); rctx.arc(cx, cy, R, 0, Math.PI * 2); rctx.fill();

  rctx.strokeStyle = 'rgba(16, 245, 120, 0.13)';
  rctx.lineWidth = 1;
  for (let i = 1; i <= 4; i++) {
    rctx.beginPath(); rctx.arc(cx, cy, (R / 4) * i, 0, Math.PI * 2); rctx.stroke();
  }

  rctx.strokeStyle = 'rgba(16, 245, 120, 0.08)';
  for (let deg = 0; deg < 360; deg += 45) {
    const rad = (deg - 90) * Math.PI / 180;
    rctx.beginPath(); rctx.moveTo(cx, cy);
    rctx.lineTo(cx + Math.cos(rad) * R, cy + Math.sin(rad) * R);
    rctx.stroke();
  }

  for (let i = 0; i < 4; i++) {
    smoothAngles[i] = lerpAngle(smoothAngles[i], targetAngles[i], 0.18);
    smoothDists[i] += (targetDists[i] - smoothDists[i]) * 0.2;

    const rad = (smoothAngles[i] - 90) * Math.PI / 180;
    const clamped = Math.max(6, Math.min(smoothDists[i], MAX_CM));
    const len = (clamped / MAX_CM) * R;
    const col = BEAMS[i];
    const halfCone = i === 0 ? 0.14 : 0.075;

    const grad = rctx.createRadialGradient(cx, cy, 4, cx, cy, len);
    grad.addColorStop(0, `rgba(${col.rgb}, 0.04)`);
    grad.addColorStop(1, `rgba(${col.rgb}, 0.34)`);
    rctx.fillStyle = grad;
    rctx.beginPath();
    rctx.moveTo(cx, cy);
    rctx.arc(cx, cy, len, rad - halfCone, rad + halfCone);
    rctx.closePath();
    rctx.fill();

    rctx.strokeStyle = `rgba(${col.rgb}, 0.85)`;
    rctx.lineWidth = 1.25;
    rctx.beginPath(); rctx.moveTo(cx, cy);
    rctx.lineTo(cx + Math.cos(rad) * len, cy + Math.sin(rad) * len);
    rctx.stroke();

    const tx = cx + Math.cos(rad) * len;
    const ty = cy + Math.sin(rad) * len;
    rctx.shadowColor = col.hex;
    rctx.shadowBlur = 12;
    rctx.fillStyle = col.hex;
    rctx.beginPath(); rctx.arc(tx, ty, 4, 0, Math.PI * 2); rctx.fill();
    rctx.shadowBlur = 0;
  }

  while (trail.length > 0 && now - trail[0].t > 5000) trail.shift();
  for (const p of trail) {
    const a = Math.max(0, 1 - (now - p.t) / 5000);
    rctx.fillStyle = `rgba(16, 245, 120, ${(a * 0.7).toFixed(2)})`;
    rctx.beginPath(); rctx.arc(cx + p.nx * R, cy + p.ny * R, 2.2, 0, Math.PI * 2); rctx.fill();
  }

  rctx.fillStyle = '#10f578';
  rctx.shadowColor = '#10f578';
  rctx.shadowBlur = 10;
  rctx.beginPath(); rctx.arc(cx, cy, 3.5, 0, Math.PI * 2); rctx.fill();
  rctx.shadowBlur = 0;
}

let heroAng = -0.5;
function drawHero() {
  if (activeView !== 'site') return;
  const w = window.innerWidth, h = window.innerHeight;
  const cx = w * 0.70, cy = h * 0.56, R = Math.max(w, h) * 0.56;
  hctx.clearRect(0, 0, w, h);

  hctx.strokeStyle = 'rgba(16, 245, 120, 0.08)';
  hctx.lineWidth = 1;
  for (let i = 1; i <= 4; i++) {
    hctx.beginPath(); hctx.arc(cx, cy, (R / 4) * i, 0, Math.PI * 2); hctx.stroke();
  }
  for (let a = 0; a < 360; a += 30) {
    const rad = a * Math.PI / 180;
    hctx.beginPath(); hctx.moveTo(cx, cy); hctx.lineTo(cx + Math.cos(rad) * R, cy + Math.sin(rad) * R); hctx.stroke();
  }

  heroAng += 0.011;
  for (let s = 0; s < 24; s++) {
    const a0 = heroAng - s * 0.03;
    const a1 = heroAng - (s + 1) * 0.03;
    hctx.fillStyle = `rgba(16, 245, 120, ${(0.20 * (1 - s / 24)).toFixed(3)})`;
    hctx.beginPath(); hctx.moveTo(cx, cy); hctx.arc(cx, cy, R, a1, a0); hctx.closePath(); hctx.fill();
  }
}

function tick() { drawRadar(); drawHero(); requestAnimationFrame(tick); }
requestAnimationFrame(tick);

function setBar(barId, txtId, cm) {
  const pct = Math.max(0, Math.min(100, (cm / MAX_CM) * 100));
  document.getElementById(barId).style.width = `${pct.toFixed(0)}%`;
  document.getElementById(txtId).textContent = `${Math.round(cm)} cm`;
}

function ackAlert(key, btn) {
  ackSet.add(key);
  btn.textContent = 'ACKNOWLEDGED';
  btn.classList.add('done');
}

async function poll() {
  try {
    const res = await fetch('/api/data');
    const d = await res.json();

    document.getElementById('liveBadge').className = 'live-badge';
    document.getElementById('liveTxt').textContent = 'LIVE';

    const armed = !!d.system_armed;
    const icon = document.getElementById('armIcon');
    icon.className = 'arm-icon' + (armed ? '' : ' disarmed');
    icon.innerHTML = armed ? SVG_ARMED : SVG_DISARMED;
    document.getElementById('armTitle').textContent = armed ? 'System Armed' : 'System Disarmed';
    document.getElementById('topArmBtn').textContent = armed ? 'Disarm' : 'Arm';
    document.getElementById('alarmStrip').style.display = d.alarm_active ? 'block' : 'none';

    document.getElementById('mAngle').textContent = `${d.servo_angle}°`;
    document.getElementById('mClients').textContent = `${d.ap_clients}`;
    document.getElementById('mUptime').textContent = fmtUptime(d.uptime_seconds);
    document.getElementById('mAi').textContent = d.ai_anomaly ? `Anomaly (${d.ai_score.toFixed(2)})` : 'Nominal';
    document.getElementById('mAi').style.color = d.ai_anomaly ? 'var(--amber)' : 'var(--text)';

    document.getElementById('occInside').textContent = d.people_inside;
    document.getElementById('occIn').textContent = d.total_entered;
    document.getElementById('occOut').textContent = d.total_exited;

    setBar('b1', 'd1Txt', d.dist_1);
    setBar('b2', 'd2Txt', d.dist_2);
    setBar('b3', 'd3Txt', d.dist_3);
    setBar('b4', 'd4Txt', d.dist_4);

    document.getElementById('hsServo').textContent = String(d.servo_angle).padStart(3, '0') + '°';
    document.getElementById('hsClear').textContent = `${Math.round(d.dist_1)}cm`;
    document.getElementById('fcDist').textContent  = `${Math.round(d.dist_1)} cm`;
    document.getElementById('hsAlarm').textContent = d.alarm_active ? 'BREACH' : 'CLEAR';
    document.getElementById('hsAlarm').style.color = d.alarm_active ? 'var(--red)' : 'var(--green)';
    document.getElementById('fcArm').textContent   = armed ? 'ARMED' : 'DISARMED';
    document.getElementById('fcArm').style.color   = armed ? 'var(--green)' : 'var(--red)';

    targetAngles = [d.angle_1, d.angle_2, d.angle_3, d.angle_4];
    targetDists  = [d.dist_1,  d.dist_2,  d.dist_3,  d.dist_4];

    const now = performance.now();
    for (let i = 0; i < 4; i++) {
      if (targetDists[i] > 2 && targetDists[i] < MAX_CM - 2) {
        const rad = (targetAngles[i] - 90) * Math.PI / 180;
        const frac = targetDists[i] / MAX_CM;
        trail.push({ nx: Math.cos(rad) * frac, ny: Math.sin(rad) * frac, t: now });
      }
    }

    if (d.alerts && d.alerts.length > 0) {
      document.getElementById('eventLog').innerHTML = d.alerts.map(a => {
        const isBreach = a.source === 'IR1' || a.source === 'IR2';
        const key = `${a.uptime}-${a.source}-${a.message}`;
        const isAck = ackSet.has(key);
        return `<div class="log-entry ${isBreach ? 'breach' : ''}">
          <div class="log-hdr">
            <span class="log-src">${a.source}</span>
            <span class="log-time">T+${fmtUptime(a.uptime)}</span>
          </div>
          <div class="log-msg">${a.message}</div>
          ${isBreach ? `<button class="ack-btn ${isAck ? 'done' : ''}" onclick="ackAlert('${key}', this)">${isAck ? 'ACKNOWLEDGED' : 'ACKNOWLEDGE'}</button>` : ''}
        </div>`;
      }).join('');
    }
  } catch (e) {
    document.getElementById('liveBadge').className = 'live-badge offline';
    document.getElementById('liveTxt').textContent = 'OFFLINE';
  }
}

async function toggleArm() {
  await fetch('/api/toggle-arm', { method: 'POST' });
  poll();
}

setInterval(poll, 220);
poll();
</script>
</body>
</html>
)rawliteral";

// ---------------------------------------------------------------------------
// Forward decls
// ---------------------------------------------------------------------------
void startAccessPoint();
void setupWebServer();
void handleRoot();
void handleApiData();
void handleToggleArm();
void logAlertEvent(const char* source, const char* message);

void stepSweepNonBlocking();
void readUltrasonicBank();
long readEchoCm(uint8_t echoPin);
long readHw870Cm(uint8_t pin);
void readIrSensors();
void enforceIrOnlyBuzzer();     // <-- the ONLY function allowed to touch the buzzer
void updateOccupancy();
void handleTouchArmDisarm();
void updateOled();
void runEdgeImpulseInference();

// ---------------------------------------------------------------------------
// setup / loop
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  // Front HC-SR04 Ultrasonic
  pinMode(PIN_ECHO_1, INPUT);
  pinMode(PIN_TRIG, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);

  // Left, Right, Back HW-870 (TCRT5000)
  pinMode(PIN_HW870_LEFT, INPUT);
  pinMode(PIN_HW870_RIGHT, INPUT);
  pinMode(PIN_HW870_BACK, INPUT);

  pinMode(PIN_IR_1, INPUT_PULLUP);
  pinMode(PIN_IR_2, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_TOUCH, INPUT_PULLUP);

  ESP32PWM::allocateTimer(0);
  turretServo.setPeriodHertz(50);
  turretServo.attach(PIN_SERVO, SERVO_PULSE_MIN_US, SERVO_PULSE_MAX_US);
  turretServo.write(servoAngle);

  if (!oled.begin(OLED_ADDR, true)) {
    Serial.println(F("OLED init failed — check wiring/address"));
  }
  oled.clearDisplay();
  oled.setTextColor(SH110X_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.println(F("WAREHOUSE RADAR"));
  oled.println(F("Starting AP..."));
  oled.display();

  startAccessPoint();
  setupWebServer();
}

void loop() {
  // 1) Time-critical / safety-critical work first, every loop iteration.
  readIrSensors();
  enforceIrOnlyBuzzer();
  updateOccupancy();
  handleTouchArmDisarm();

  // 2) Non-blocking sweep + spatial mapping.
  stepSweepNonBlocking();

  // 3) Edge Impulse inference hook (advisory, dashboard-only).
  runEdgeImpulseInference();

  // 4) Local UI (OLED + ESP32 Web Server).
  updateOled();
  server.handleClient();
}

// ---------------------------------------------------------------------------
// ESP32 Own Wi-Fi (SoftAP) + Local Web Server
// ---------------------------------------------------------------------------
void startAccessPoint() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  IPAddress ip = WiFi.softAPIP();
  Serial.printf("AP started! SSID: %s | Password: %s\n", AP_SSID, AP_PASSWORD);
  Serial.print("Open dashboard at: http://");
  Serial.println(ip);
}

void setupWebServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/data", HTTP_GET, handleApiData);
  server.on("/api/toggle-arm", HTTP_POST, handleToggleArm);
  server.begin();
}

void handleRoot() {
  server.send_P(200, "text/html", DASHBOARD_HTML);
}

void handleApiData() {
  StaticJsonDocument<1536> doc;
  doc["servo_angle"] = servoAngle;
  doc["dist_1"] = distanceCm[0];
  doc["dist_2"] = distanceCm[1];
  doc["dist_3"] = distanceCm[2];
  doc["dist_4"] = distanceCm[3];
  doc["angle_1"] = sensorAbsAngle[0];
  doc["angle_2"] = sensorAbsAngle[1];
  doc["angle_3"] = sensorAbsAngle[2];
  doc["angle_4"] = sensorAbsAngle[3];
  doc["ir_1"] = ir1Breached;
  doc["ir_2"] = ir2Breached;
  doc["alarm_active"] = alarmActive;
  doc["system_armed"] = systemArmed;
  doc["ai_anomaly"] = aiAnomalyFlag;
  doc["ai_score"] = aiAnomalyScore;
  doc["people_inside"] = peopleInside;
  doc["total_entered"] = totalEntered;
  doc["total_exited"] = totalExited;
  doc["uptime_seconds"] = millis() / 1000;
  doc["ap_clients"] = WiFi.softAPgetStationNum();

  JsonArray alerts = doc.createNestedArray("alerts");
  for (uint8_t i = 0; i < alertCount; i++) {
    int idx = (alertHead - 1 - i + MAX_ALERTS) % MAX_ALERTS;
    JsonObject a = alerts.createNestedObject();
    a["uptime"] = alertLog[idx].uptimeSec;
    a["source"] = alertLog[idx].source;
    a["message"] = alertLog[idx].message;
  }

  String json;
  serializeJson(doc, json);
  server.send(200, "application/json", json);
}

void handleToggleArm() {
  systemArmed = !systemArmed;
  logAlertEvent("DASHBOARD", systemArmed ? "Armed via web UI" : "Disarmed via web UI");
  server.send(200, "application/json", systemArmed ? "{\"armed\":true}" : "{\"armed\":false}");
}

void logAlertEvent(const char* source, const char* message) {
  alertLog[alertHead].uptimeSec = millis() / 1000;
  strncpy(alertLog[alertHead].source, source, sizeof(alertLog[alertHead].source) - 1);
  alertLog[alertHead].source[sizeof(alertLog[alertHead].source) - 1] = '\0';
  strncpy(alertLog[alertHead].message, message, sizeof(alertLog[alertHead].message) - 1);
  alertLog[alertHead].message[sizeof(alertLog[alertHead].message) - 1] = '\0';

  alertHead = (alertHead + 1) % MAX_ALERTS;
  if (alertCount < MAX_ALERTS) alertCount++;
}

// ---------------------------------------------------------------------------
// Non-blocking servo sweep + Front HC-SR04 + 3x HW-870 capture
// ---------------------------------------------------------------------------
void stepSweepNonBlocking() {
  unsigned long now = millis();
  if (now - lastStepMs < SWEEP_STEP_INTERVAL_MS) return;
  lastStepMs = now;

  turretServo.write(servoAngle);
  readUltrasonicBank();

  servoAngle += servoDir * SWEEP_STEP_DEG;
  if (servoAngle >= SWEEP_MAX_DEG) {
    servoAngle = SWEEP_MAX_DEG;
    servoDir = -1;
  } else if (servoAngle <= SWEEP_MIN_DEG) {
    servoAngle = SWEEP_MIN_DEG;
    servoDir = 1;
  }
}

long readHw870Cm(uint8_t pin) {
#if HW870_USE_ANALOG
  // ESP32 12-bit ADC: 0 (very close/reflective) to 4095 (clear/far)
  int raw = analogRead(pin);
  long cm = map(raw, 0, 4095, 2, ULTRASONIC_MAX_CM);
  return constrain(cm, 2, ULTRASONIC_MAX_CM);
#else
  // Standard 3-pin HW-870 pulls OUT LOW when an object is detected
  return (digitalRead(pin) == LOW) ? HW870_DETECT_CM : (long)ULTRASONIC_MAX_CM;
#endif
}

void readUltrasonicBank() {
  // 1) Front HC-SR04 ultrasonic sensor
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(12);
  digitalWrite(PIN_TRIG, LOW);
  distanceCm[0] = readEchoCm(PIN_ECHO_1);

  // 2) Left, Right, Back HW-870 sensors
  distanceCm[1] = readHw870Cm(PIN_HW870_LEFT);
  distanceCm[2] = readHw870Cm(PIN_HW870_RIGHT);
  distanceCm[3] = readHw870Cm(PIN_HW870_BACK);

  for (uint8_t i = 0; i < 4; i++) {
    float abs = fmod(servoAngle + i * SENSOR_ANGLE_OFFSET, 360.0f);
    sensorAbsAngle[i] = abs;
  }
}

long readEchoCm(uint8_t echoPin) {
  unsigned long duration = pulseIn(echoPin, HIGH, ULTRASONIC_TIMEOUT_US);
  if (duration == 0) return (long)ULTRASONIC_MAX_CM;
  float cm = duration / 58.0f;
  if (cm > ULTRASONIC_MAX_CM) cm = ULTRASONIC_MAX_CM;
  return (long)cm;
}

// ---------------------------------------------------------------------------
// IR intrusion detection — the ONLY sensor path allowed to sound the buzzer
// ---------------------------------------------------------------------------
void readIrSensors() {
  ir1Breached = (digitalRead(PIN_IR_1) == LOW);
  ir2Breached = (digitalRead(PIN_IR_2) == LOW);
}

void enforceIrOnlyBuzzer() {
  // === CRITICAL LOGIC RULE ===
  // Single source of truth for the buzzer: reads ONLY ir1Breached / ir2Breached.
  bool shouldAlarm = systemArmed && (ir1Breached || ir2Breached);

  if (shouldAlarm && !alarmActive) {
    alarmActive = true;
    logAlertEvent(ir1Breached ? "IR1" : "IR2", "Breach detected");
  } else if (!shouldAlarm && alarmActive) {
    alarmActive = false;
    digitalWrite(PIN_BUZZER, LOW);
    buzzerPulseOn = false;
  }

  if (!alarmActive) return;

  unsigned long now = millis();
  unsigned long elapsed = now - buzzerPulseStart;
  unsigned long phaseLen = buzzerPulseOn ? BUZZER_PULSE_MS : BUZZER_PULSE_GAP_MS;

  if (elapsed >= phaseLen) {
    buzzerPulseStart = now;
    buzzerPulseOn = !buzzerPulseOn;
    digitalWrite(PIN_BUZZER, buzzerPulseOn ? HIGH : LOW);
  }
}

// ---------------------------------------------------------------------------
// Occupancy counting — dual-role use of IR1/IR2
// ---------------------------------------------------------------------------
void updateOccupancy() {
  unsigned long now = millis();

  int entryState = ir1Breached ? LOW : HIGH;
  if (entryState == LOW && lastIr1EdgeState == HIGH && (now - lastEntryEventMs) > OCCUPANCY_DEBOUNCE_MS) {
    lastEntryEventMs = now;
    totalEntered++;
    peopleInside++;
  }
  lastIr1EdgeState = entryState;

  int exitState = ir2Breached ? LOW : HIGH;
  if (exitState == LOW && lastIr2EdgeState == HIGH && (now - lastExitEventMs) > OCCUPANCY_DEBOUNCE_MS) {
    lastExitEventMs = now;
    totalExited++;
    if (peopleInside > 0) peopleInside--;
  }
  lastIr2EdgeState = exitState;
}

// ---------------------------------------------------------------------------
// Touch sensor — arm / disarm / manual override
// ---------------------------------------------------------------------------
void handleTouchArmDisarm() {
  bool touched = (digitalRead(PIN_TOUCH) == LOW);
  unsigned long now = millis();

  if (touched && !lastTouchState && (now - lastTouchChangeMs > TOUCH_DEBOUNCE_MS)) {
    systemArmed = !systemArmed;
    lastTouchChangeMs = now;
    logAlertEvent("SYSTEM", systemArmed ? "Armed via touch override" : "Disarmed via touch override");
    if (!systemArmed) {
      alarmActive = false;
      digitalWrite(PIN_BUZZER, LOW);
    }
  }
  lastTouchState = touched;
}

// ---------------------------------------------------------------------------
// OLED status display (SH1106 128x64)
// ---------------------------------------------------------------------------
void updateOled() {
  static unsigned long lastDraw = 0;
  if (millis() - lastDraw < 150) return;
  lastDraw = millis();

  oled.clearDisplay();
  oled.setCursor(0, 0);
  oled.setTextSize(1);

  oled.print(systemArmed ? F("ARMED ") : F("DISARM "));
  oled.printf("AP:%d\n", WiFi.softAPgetStationNum());

  oled.printf("ANG:%-3d IR:%c%c\n", servoAngle, ir1Breached ? '1' : '_', ir2Breached ? '2' : '_');
  oled.printf("D1:%3d D2:%3d\n", (int)distanceCm[0], (int)distanceCm[1]);
  oled.printf("D3:%3d D4:%3d\n", (int)distanceCm[2], (int)distanceCm[3]);
  oled.printf("OCC:%d IN:%lu OUT:%lu\n", peopleInside, totalEntered, totalExited);

  if (alarmActive) {
    oled.setTextSize(2);
    oled.setCursor(0, 48);
    oled.print(F("ALARM!"));
  } else if (aiAnomalyFlag) {
    oled.setCursor(0, 56);
    oled.print(F("AI: anomaly flagged"));
  } else {
    oled.setCursor(0, 56);
    oled.print(F("http://192.168.4.1"));
  }

  oled.display();
}

// ---------------------------------------------------------------------------
// Edge Impulse hook (advisory-only)
// ---------------------------------------------------------------------------
void runEdgeImpulseInference() {
  // Stub preserved for Edge Impulse C++ library integration.
}
