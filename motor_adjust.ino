#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

// --- Wi-Fi Access Point (Portal) Settings ---
const char* AP_SSID     = "WindowMotor-Portal";
const char* AP_PASSWORD = "window123"; // At least 8 characters (or use "" for open Wi-Fi)
const byte  DNS_PORT    = 53;

// --- ESP32 Motor Driver Pin Definitions ---
const int motorIn1    = 25;  // Close direction
const int motorIn2    = 26;  // Open direction
const int motorEnable = 27;  // PWM speed pin (0 - 255)

// --- PWM Settings (8-bit: 0 - 255) ---
const int pwmFreq       = 5000;
const int pwmResolution = 8;

// --- Adjustable Motor Parameters ---
int openSpeed              = 200;   // PWM speed for opening (0 - 255)
int closeSpeed             = 200;   // PWM speed for closing (0 - 255)
unsigned long openTimeMs   = 3000;  // Run duration (ms) for opening
unsigned long closeTimeMs  = 3000;  // Run duration (ms) for closing
unsigned long fullStrokeMs = 3000;  // Full 0-180 deg travel time (ms)

DNSServer dnsServer;
WebServer server(80);

// --- Motor & Helper Functions ---

unsigned long angleToMs(int degrees) {
  return (fullStrokeMs * (unsigned long)degrees) / 180UL;
}

void stopMotor() {
  digitalWrite(motorIn1, LOW);
  digitalWrite(motorIn2, LOW);
  ledcWrite(motorEnable, 0);
}

void runMotorOpen(int pwmSpeed, unsigned long durationMs) {
  pwmSpeed = constrain(pwmSpeed, 0, 255);
  digitalWrite(motorIn1, LOW);
  digitalWrite(motorIn2, HIGH);
  ledcWrite(motorEnable, pwmSpeed);
  delay(durationMs);
  stopMotor();
}

void runMotorClose(int pwmSpeed, unsigned long durationMs) {
  pwmSpeed = constrain(pwmSpeed, 0, 255);
  digitalWrite(motorIn1, HIGH);
  digitalWrite(motorIn2, LOW);
  ledcWrite(motorEnable, pwmSpeed);
  delay(durationMs);
  stopMotor();
}

// --- Web UI ---

String buildHtmlPage() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Window Motor Portal</title>
  <style>
    body { font-family: Arial, sans-serif; max-width: 480px; margin: 24px auto; padding: 0 16px; }
    .row { margin-bottom: 12px; }
    label { display: block; font-weight: bold; margin-bottom: 4px; }
    input, button { padding: 8px 12px; font-size: 15px; }
    input[type="number"] { width: 100%; box-sizing: border-box; }
    .btns { display: flex; gap: 8px; margin: 16px 0; }
    button { flex: 1; cursor: pointer; }
  </style>
</head>
<body>
  <h2>Window Motor Portal</h2>

  <div class="btns">
    <button onclick="sendAction('/open')">Open</button>
    <button onclick="sendAction('/close')">Close</button>
    <button onclick="sendAction('/stop')">Stop</button>
  </div>

  <form action="/set" method="GET">
    <div class="row">
      <label>Open Speed (0 - 255)</label>
      <input type="number" name="openspeed" min="0" max="255" value=")rawliteral";
  html += String(openSpeed);
  html += R"rawliteral(">
    </div>
    <div class="row">
      <label>Close Speed (0 - 255)</label>
      <input type="number" name="closespeed" min="0" max="255" value=")rawliteral";
  html += String(closeSpeed);
  html += R"rawliteral(">
    </div>
    <div class="row">
      <label>Open Time (ms)</label>
      <input type="number" name="opentime" min="0" value=")rawliteral";
  html += String(openTimeMs);
  html += R"rawliteral(">
    </div>
    <div class="row">
      <label>Close Time (ms)</label>
      <input type="number" name="closetime" min="0" value=")rawliteral";
  html += String(closeTimeMs);
  html += R"rawliteral(">
    </div>
    <div class="row">
      <label>Full Stroke Time (ms, for 0-180 deg)</label>
      <input type="number" name="stroketime" min="1" value=")rawliteral";
  html += String(fullStrokeMs);
  html += R"rawliteral(">
    </div>
    <button type="submit">Save Values</button>
  </form>

  <form action="/angle" method="GET" style="margin-top: 20px;">
    <div class="row">
      <label>Move by Angle (0 - 180 deg)</label>
      <input type="number" name="deg" min="0" max="180" value="90">
    </div>
    <div class="btns">
      <button type="submit" name="dir" value="open">Open Angle</button>
      <button type="submit" name="dir" value="close">Close Angle</button>
    </div>
  </form>

  <p id="status"></p>
  <script>
    async function sendAction(path) {
      const res = await fetch(path);
      document.getElementById('status').innerText = await res.text();
    }
  </script>
</body>
</html>
)rawliteral";
  return html;
}

// --- HTTP & Captive Portal Route Handlers ---

void handleRoot() {
  server.send(200, "text/html", buildHtmlPage());
}

void handleNotFound() {
  // Redirect unknown domains/paths to the portal root for captive portal detection
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

void handleSet() {
  if (server.hasArg("openspeed")) {
    openSpeed = constrain(server.arg("openspeed").toInt(), 0, 255);
  }
  if (server.hasArg("closespeed")) {
    closeSpeed = constrain(server.arg("closespeed").toInt(), 0, 255);
  }
  if (server.hasArg("opentime")) {
    long v = server.arg("opentime").toInt();
    if (v >= 0) openTimeMs = (unsigned long)v;
  }
  if (server.hasArg("closetime")) {
    long v = server.arg("closetime").toInt();
    if (v >= 0) closeTimeMs = (unsigned long)v;
  }
  if (server.hasArg("stroketime")) {
    long v = server.arg("stroketime").toInt();
    if (v > 0) fullStrokeMs = (unsigned long)v;
  }
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "Updated");
}

void handleOpen() {
  server.send(200, "text/plain", "Opening window...");
  runMotorOpen(openSpeed, openTimeMs);
}

void handleClose() {
  server.send(200, "text/plain", "Closing window...");
  runMotorClose(closeSpeed, closeTimeMs);
}

void handleStop() {
  stopMotor();
  server.send(200, "text/plain", "Motor stopped.");
}

void handleAngle() {
  int deg = constrain(server.arg("deg").toInt(), 0, 180);
  String dir = server.arg("dir");
  unsigned long dur = angleToMs(deg);

  if (dir == "close") {
    closeTimeMs = dur;
    server.send(200, "text/plain", "Closing " + String(deg) + " deg (" + String(dur) + " ms)");
    runMotorClose(closeSpeed, dur);
  } else {
    openTimeMs = dur;
    server.send(200, "text/plain", "Opening " + String(deg) + " deg (" + String(dur) + " ms)");
    runMotorOpen(openSpeed, dur);
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(motorIn1, OUTPUT);
  pinMode(motorIn2, OUTPUT);
  ledcAttach(motorEnable, pwmFreq, pwmResolution);
  stopMotor();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);

  // Redirect all DNS queries to the ESP32 Access Point IP (default 192.168.4.1)
  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());

  Serial.print("Portal SSID: ");
  Serial.println(AP_SSID);
  Serial.print("Portal IP:   http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/open", handleOpen);
  server.on("/close", handleClose);
  server.on("/stop", handleStop);
  server.on("/angle", handleAngle);
  server.onNotFound(handleNotFound);
  server.begin();
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
}
