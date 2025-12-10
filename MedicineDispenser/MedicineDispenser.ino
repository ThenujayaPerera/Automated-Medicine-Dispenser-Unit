#include <WiFi.h>
#include <WebServer.h>
#include <FS.h>
#include <SPIFFS.h>
#include <time.h>
#include <esp_now.h>



#define STEP_PIN 19
#define DIR_PIN 18
const int ledPin = 21;
const int stepsPerRevolution = 20;
const int microsteps = 10;
const long totalSteps = stepsPerRevolution * microsteps;
const long delayPerStep = 2500;

WebServer server(80);

const char* ssid = "ESP32-Scheduler";
const char* password = "12345678";

const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 0;
const int daylightOffset_sec = 0;

uint8_t receiverMAC[] = {0xEC, 0xE3, 0x34, 0x7A, 0x81, 0xD5}; // Receiver MAC address: EC:E3:34:7A:81:D5

bool scheduled[24] = {false};
bool triggered[24] = {false};
bool expired[24] = {false};
time_t triggerTimes[24] = {0};
bool runLoopNow = false;
bool isRunning[24] = {false};
bool manualRunning = false;

// Stopwatch variables
unsigned long stopwatchStartTime = 0;
bool stopwatchRunning = false;
unsigned long elapsedTime = 0;

void setup() {
  Serial.begin(115200);
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(DIR_PIN, HIGH);

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ssid, password);

  Serial.println("Access Point started");
  Serial.println(WiFi.softAPIP());

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  WiFi.mode(WIFI_AP_STA);  // Enables both AP (for web UI) and STA (for ESP-NOW)
if (esp_now_init() != ESP_OK) {
  Serial.println("ESP-NOW init failed");
  return;
}

esp_now_peer_info_t peerInfo = {};
memcpy(peerInfo.peer_addr, receiverMAC, 6);
peerInfo.channel = 0;
peerInfo.encrypt = false;

if (esp_now_add_peer(&peerInfo) != ESP_OK) {
  Serial.println("Failed to add ESP-NOW peer");
}


  server.on("/", HTTP_GET, handleRoot);
  server.on("/reset", HTTP_GET, handleReset);
  server.on("/triggerLoop", HTTP_GET, handleManualTrigger);
  server.on("/setSchedule", HTTP_GET, handleSetSchedule);
  server.on("/getStopwatch", HTTP_GET, handleGetStopwatch);


  server.begin();
}

void loop() {
  server.handleClient();
  checkAndRunSchedule();

  if (runLoopNow) {
    runLoopNow = false;
    manualRunning = true;
    runStepperLoop();
    manualRunning = false;
  }

  // Update stopwatch if running
  if (stopwatchRunning) {
    // Check if all scheduled times have completed
    bool allCompleted = true;
    for (int i = 0; i < 24; i++) {
      if (scheduled[i] && !triggered[i]) {
        allCompleted = false;
        break;
      }
    }
    
    if (allCompleted) {
      stopwatchRunning = false;
      elapsedTime = millis() - stopwatchStartTime;
    }
  }
}

void checkAndRunSchedule() {
  time_t now;
  time(&now);

  for (int i = 0; i < 24; i++) {
    if (scheduled[i] && !triggered[i]) {
      if (now >= triggerTimes[i]) {
        isRunning[i] = true;
        runStepperLoop();
        triggered[i] = true;
        isRunning[i] = false;
      } else if (now > triggerTimes[i] + 60) {
        expired[i] = true;
        scheduled[i] = false;
      }
    }
  }
}

void handleSetSchedule() {
  if (server.hasArg("b")) {
    String param = server.arg("b");
    param.trim();

    // Reset all schedules
    for (int i = 0; i < 24; i++) {
      scheduled[i] = false;
      triggered[i] = false;
      expired[i] = false;
      triggerTimes[i] = 0;
    }

    time_t now;
    time(&now);

    bool anyScheduled = false;
    while (param.length() > 0) {
      int sep = param.indexOf(',');
      String pair = (sep == -1) ? param : param.substring(0, sep);
      int dash = pair.indexOf('-');
      if (dash > 0) {
        int index = pair.substring(0, dash).toInt();
        int delayMin = pair.substring(dash + 1).toInt();
        if (index >= 0 && index < 24 && delayMin > 0) {
          scheduled[index] = true;
          triggerTimes[index] = now + (delayMin * 60);
          anyScheduled = true;
        }
      }
      if (sep == -1) break;
      param = param.substring(sep + 1);
    }

    // Start stopwatch if any schedules were set
    if (anyScheduled) {
      stopwatchStartTime = millis();
      elapsedTime = 0;
      stopwatchRunning = true;
      Serial.println("Stopwatch started");
    }
  }

  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

void handleGetStopwatch() {
  unsigned long currentTime = stopwatchRunning ? (millis() - stopwatchStartTime) : elapsedTime;
  server.send(200, "text/plain", String(currentTime));
}

void handleRoot() {
  String html = R"rawliteral(
    <html><head>
    <title>Medicine Supply Scheduler</title>
    <style>
      body { font-family: sans-serif; padding: 20px; }
      .manual { background-color: #ffe599; width: 100%; margin: 10px 0; height: 40px; font-weight: bold; }
      .set-btn, .done-btn { width: 100%; height: 40px; margin-top: 10px; font-weight: bold; }
      .set-btn { background-color: #d1ffd1; }
      .done-btn { background-color: #90ee90; }
      input { margin: 0 5px; }
      .stopwatch { 
        background-color: #f0f0f0; 
        padding: 10px; 
        margin: 10px 0; 
        border-radius: 5px; 
        text-align: center;
        font-size: 1.2em;
      }
    </style>
    </head><body>
    <div style="background-color:#4CAF50; color:white; padding:15px; text-align:center; border-radius: 8px;">
      <h1>Medicine Supply Scheduler</h1>
      <p>Enter Patient's medicine supply time table </p>
    </div>
    <div class="stopwatch" id="stopwatchDisplay">Stopwatch: 00:00:00.000</div>
    <h2>Manual Trigger</h2>
    <button class="manual" id="manualTriggerBtn" onclick="triggerLoop()">Run Stepper Motor and Vibrating Loop</button>

    <h2>Set Time (hours and minutes) </h2>
    <form id="scheduleForm">
  )rawliteral";

  time_t now;
  time(&now);
  
  for (int i = 0; i < 24; i++) {
    html += "<div><label>Input " + String(i + 1) + ": </label>";
    
    if (scheduled[i] && triggerTimes[i] > now) {
      long remaining = triggerTimes[i] - now;
      int hours = remaining / 3600;
      int minutes = (remaining % 3600) / 60;
      html += "<input type='number' id='hour" + String(i) + "' value='" + String(hours) + "' min='0' style='width:50px;' />";
      html += "<input type='number' id='min" + String(i) + "' value='" + String(minutes) + "' min='0' style='width:50px;' />";
    } else {
      html += "<input type='number' id='hour" + String(i) + "' placeholder='hr' min='0' style='width:50px;' />";
      html += "<input type='number' id='min" + String(i) + "' placeholder='min' min='0' style='width:50px;' />";
    }
    
    html += "<span id='status" + String(i) + "'></span></div>";
  }

  html += R"rawliteral(
    </form>
    <button class='set-btn' id="setBtn" onclick='setSchedule()'>Set Schedule</button>
    <form action="/reset" method="get">
      <button style="width: 100%; height: 40px;">Reset All</button>
    </form>

    <script>
      function setSchedule() {
        let params = [];
        for (let i = 0; i < 24; i++) {
          const h = document.getElementById('hour' + i).value;
          const m = document.getElementById('min' + i).value;
          if (h !== '' || m !== '') {
            const totalMin = (parseInt(h || '0') * 60) + parseInt(m || '0');
            if (totalMin > 0) {
              params.push(i + '-' + totalMin);
            }
          }
        }
        if (params.length > 0) {
          window.location.href = '/setSchedule?b=' + params.join(',');
        }
      }

      function triggerLoop() {
        const btn = document.getElementById('manualTriggerBtn');
        btn.disabled = true;
        btn.className = 'running';
        btn.innerText = "Running...";
        fetch('/triggerLoop').then(() => {
          setTimeout(() => {
            btn.disabled = false;
            btn.innerText = "Run Stepper Motor and Vibrating Loop";
            btn.className = 'manual';
          }, 4000);
        });
      }

      function formatTime(ms) {
        let hours = Math.floor(ms / 3600000);
        ms = ms % 3600000;
        let minutes = Math.floor(ms / 60000);
        ms = ms % 60000;
        let seconds = Math.floor(ms / 1000);
        ms = ms % 1000;
        
        return (hours < 10 ? '0' : '') + hours + ':' + 
               (minutes < 10 ? '0' : '') + minutes + ':' + 
               (seconds < 10 ? '0' : '') + seconds + '.' + 
               (ms < 100 ? (ms < 10 ? '00' : '0') : '') + ms;
      }

      function updateStopwatch() {
        fetch('/getStopwatch')
          .then(response => response.text())
          .then(time => {
            document.getElementById('stopwatchDisplay').innerText = 'Stopwatch: ' + formatTime(parseInt(time));
          });
      }

      const scheduled = [)rawliteral";

  for (int i = 0; i < 24; i++) {
    if (i > 0) html += ",";
    html += scheduled[i] ? "true" : "false";
  }
  html += "];\nconst triggered = [";
  for (int i = 0; i < 24; i++) {
    if (i > 0) html += ",";
    html += triggered[i] ? "true" : "false";
  }
  html += "];\nconst expired = [";
  for (int i = 0; i < 24; i++) {
    if (i > 0) html += ",";
    html += expired[i] ? "true" : "false";
  }
  html += "];\nconst running = [";
  for (int i = 0; i < 24; i++) {
    if (i > 0) html += ",";
    html += isRunning[i] ? "true" : "false";
  }
  html += "];\n";

  html += R"rawliteral(
      function applyStatusColors() {
        for (let i = 0; i < 24; i++) {
          const status = document.getElementById('status' + i);
          if (running[i]) status.innerText = ' ⏳ Running';
          else if (triggered[i]) status.innerText = '## Done ##';
          else if (scheduled[i]) status.innerText = '## Scheduled ##';
          else if (expired[i]) status.innerText = 'Expired';
          else status.innerText = '';
        }
      }
      applyStatusColors();
      setInterval(updateStopwatch, 100);
      setInterval(() => location.reload(), 30000);
    </script>
    </body></html>
  )rawliteral";

  server.send(200, "text/html", html);
}

void handleManualTrigger() {
  runLoopNow = true;
  server.send(200, "text/plain", "OK");
}

void handleReset() {
  for (int i = 0; i < 24; i++) {
    scheduled[i] = false;
    triggered[i] = false;
    expired[i] = false;
    isRunning[i] = false;
    triggerTimes[i] = 0;
  }
  stopwatchRunning = false;
  elapsedTime = 0;
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

void runStepperLoop() {

uint8_t msg[] = {1};
esp_err_t result = esp_now_send(receiverMAC, msg, sizeof(msg));
if (result == ESP_OK) {
  Serial.println("Vibration signal sent via ESP-NOW.");
} else {
  Serial.println("Failed to send vibration signal.");
}


  for (long i = 0; i < totalSteps; i++) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(delayPerStep);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(delayPerStep);
  }

  digitalWrite(ledPin, HIGH);
  delay(3000);
  digitalWrite(ledPin, LOW);
}
